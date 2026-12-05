#include "logfeed.h"

#include <QDateTime>
#include <QTimeZone>

#include "details.h"

// Very long logs make the view slow, so only the newest megabyte of text is kept.
static const qsizetype kMaxChars = 1024 * 1024;
// Far more lines per batch than anyone can read, so following skips ahead instead of working flat out.
static const qsizetype kBatchLines = 10000;
static const int kSkipTail = 1000;
// A flood redraws the list less often, since nobody reads thousands of lines a second.
static const qsizetype kBusyLines = 500;

LogFeed::LogFeed(QString socketPath, QObject *parent) : QObject(parent), m_http(std::move(socketPath))
{
    connect(&m_http, &dockyard::HttpStream::data, this, [this](const QByteArray &bytes) { append(m_demux.feed(bytes)); });
    connect(&m_http, &dockyard::HttpStream::failed, this, &LogFeed::failed);
    connect(&m_http, &dockyard::HttpStream::closed, this, &LogFeed::finish);
    connect(&m_compose, &dockyard::ComposeRunner::output, this, &LogFeed::appendCompose);
    // A busy container sends many small reads, so new lines go to the view in batches.
    m_batch.setSingleShot(true);
    m_batch.setInterval(250);
    connect(&m_batch, &QTimer::timeout, this, &LogFeed::flush);
    connect(&m_compose, &dockyard::ComposeRunner::finished, this, [this] {
        if (!m_stopping)
            finish();
    });
}

void LogFeed::setFollowing(bool on)
{
    if (m_following == on)
        return;
    m_following = on;
    emit stateChanged();
    if (on && !m_id.isEmpty())
        load(m_kind, m_id);
    else if (!on)
        stop();
}

void LogFeed::setSince(int seconds)
{
    if (m_since == seconds)
        return;
    m_since = seconds;
    emit stateChanged();
    if (!m_id.isEmpty())
        load(m_kind, m_id);
}

void LogFeed::load(const QString &kind, const QString &id)
{
    stop();
    m_kind = kind;
    m_id = id;
    m_lines.clear();
    m_chars = 0;
    emit reset();
    start(m_tail);
}

void LogFeed::resume(qint64 startedNanos)
{
    if (!m_following || m_id.isEmpty())
        return;
    // Docker keeps the old follow stream open after a restart but sends nothing more on it.
    stop();
    start(-1, startedNanos);
}

void LogFeed::clear()
{
    stop();
    m_id.clear();
    m_lines.clear();
    m_chars = 0;
    m_following = false;
    emit reset();
    emit stateChanged();
}

void LogFeed::start(int tail, qint64 startedNanos)
{
    m_demux = {};
    m_partial.clear();
    const QString tailText = tail < 0 ? QStringLiteral("all") : QString::number(tail);
    if (m_kind == "compose") {
        QStringList args{"logs", "--no-color", "--tail", tailText};
        if (startedNanos > 0)
            args << "--since" << QDateTime::fromMSecsSinceEpoch(startedNanos / 1000000, QTimeZone::UTC).toString(Qt::ISODateWithMs);
        else if (m_since > 0)
            args << "--since" << QString::number(m_since) + "s";
        if (m_following)
            args << "--follow";
        m_compose.run(m_id, args);
        return;
    }
    const QString since = startedNanos > 0
        ? QStringLiteral("%1.%2").arg(startedNanos / 1000000000).arg(startedNanos % 1000000000, 9, 10, QChar('0'))
        : QString::number(m_since > 0 ? QDateTime::currentSecsSinceEpoch() - m_since : 0);
    const QString query = QStringLiteral("/logs?stdout=1&stderr=1&tail=%1&since=%2&follow=%3").arg(tailText, since).arg(m_following ? 1 : 0);
    m_http.open(dockyard::inspectPath("container", m_id).replace("/json", query));
}

void LogFeed::stop()
{
    flush();
    m_stopping = true;
    m_http.close();
    m_compose.stop();
    m_stopping = false;
}

void LogFeed::append(const QStringList &lines)
{
    if (m_skipping)
        return;
    m_pending += lines;
    if (m_following && m_pending.size() >= kBatchLines) {
        m_skipping = true;
        m_http.close();
    }
    if (!m_pending.isEmpty() && !m_batch.isActive())
        m_batch.start();
}

void LogFeed::skipAhead()
{
    m_skipping = false;
    stop();
    append({QStringLiteral("Dockyard skipped lines here because the container logs faster than they can be shown.")});
    start(kSkipTail);
}

void LogFeed::flush()
{
    m_batch.stop();
    if (m_pending.isEmpty())
        return;
    QStringList lines = std::exchange(m_pending, {});
    const qsizetype before = m_lines.size();
    m_lines += lines;
    for (const QString &line : std::as_const(lines))
        m_chars += line.size();
    qsizetype dropped = 0;
    while (m_chars > kMaxChars && dropped < m_lines.size())
        m_chars -= m_lines.at(dropped++).size();
    m_lines.remove(0, dropped);
    // Under a flood most of a batch is over the cap already, so the view only gets what it keeps.
    if (dropped > before)
        lines.remove(0, dropped - before);
    emit appended(lines, int(qMin(dropped, before)));
    m_batch.setInterval(lines.size() >= kBusyLines ? 1000 : 250);
    if (m_skipping)
        skipAhead();
}

void LogFeed::appendCompose(const QString &text)
{
    QStringList lines = (m_partial + text).split('\n');
    m_partial = lines.takeLast();
    append(lines);
}

void LogFeed::finish()
{
    append(m_demux.flush());
    if (!m_partial.isEmpty())
        append({std::exchange(m_partial, QString())});
    flush();
    if (m_lines.isEmpty() && !m_following)
        append({QStringLiteral("No log output yet.")});
}
