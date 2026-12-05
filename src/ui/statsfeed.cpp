#include "statsfeed.h"

#include <QLocale>

#include "details.h"

// The chart moves once a second, so this keeps the last minute.
static const int kHistory = 60;

StatsFeed::StatsFeed(QString socketPath, QObject *parent) : QObject(parent), m_socketPath(std::move(socketPath))
{
    m_tick.setInterval(1000);
    connect(&m_tick, &QTimer::timeout, this, &StatsFeed::sample);
}

void StatsFeed::setContainers(const QStringList &ids)
{
    std::erase_if(m_sources, [&](const auto &entry) { return !ids.contains(entry.first); });
    for (const QString &id : ids) {
        auto &source = m_sources[id];
        if (source) {
            // A container that stopped and started again ended its old stream.
            if (m_watching && !source->http.isActive())
                open(id, *source);
            continue;
        }
        source = std::make_unique<Source>(m_socketPath);
        connect(&source->http, &dockyard::HttpStream::data, this, [this, s = source.get()](const QByteArray &bytes) {
            s->buffer.append(bytes);
            for (const QJsonObject &json : dockyard::takeJsonLines(s->buffer)) {
                s->latest = dockyard::parseStats(json);
                s->seen = true;
            }
        });
        if (m_watching)
            open(id, *source);
    }
    m_sources.empty() ? stop() : m_tick.start();
}

void StatsFeed::open(const QString &id, Source &source)
{
    source.buffer.clear();
    source.http.open(dockyard::inspectPath("container", id).replace("/json", "/stats?stream=1"));
}

void StatsFeed::setWatching(bool watching)
{
    if (m_watching == watching)
        return;
    m_watching = watching;
    // Nothing streams while the chart is off screen, so a hidden window costs no stats traffic.
    for (auto &[id, source] : m_sources)
        watching ? open(id, *source) : source->http.close();
    watching && !m_sources.empty() ? m_tick.start() : m_tick.stop();
    emit watchingChanged();
}

void StatsFeed::stop()
{
    m_sources.clear();
    m_tick.stop();
    m_cpuHistory.clear();
    m_memoryHistory.clear();
    m_memory.clear();
    emit changed();
}

void StatsFeed::sample()
{
    dockyard::ContainerStats total;
    bool any = false;
    for (const auto &[id, source] : m_sources) {
        any |= source->seen;
        total.cpuPercent += source->latest.cpuPercent;
        total.memoryUsed += source->latest.memoryUsed;
        total.memoryLimit = qMax(total.memoryLimit, source->latest.memoryLimit);
    }
    if (!any)
        return;
    m_cpuHistory.append(total.cpuPercent);
    m_memoryHistory.append(double(total.memoryUsed));
    if (m_cpuHistory.size() > kHistory) {
        m_cpuHistory.removeFirst();
        m_memoryHistory.removeFirst();
    }
    const QLocale locale;
    const QString used = locale.formattedDataSize(total.memoryUsed);
    m_memory = m_sources.size() > 1 ? QStringLiteral("%1 in %2 containers").arg(used).arg(m_sources.size())
             : total.memoryLimit > 0 ? QStringLiteral("%1 of %2").arg(used, locale.formattedDataSize(total.memoryLimit))
                                     : used;
    emit changed();
}
