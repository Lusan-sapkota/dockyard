#include "statsfeed.h"

#include <QLocale>

#include "details.h"
#include "stats.h"

// One sample arrives about every second, so this keeps the last minute.
static const int kHistory = 60;

StatsFeed::StatsFeed(QString socketPath, QObject *parent) : QObject(parent), m_http(std::move(socketPath))
{
    connect(&m_http, &dockyard::HttpStream::data, this, &StatsFeed::read);
}

void StatsFeed::start(const QString &containerId)
{
    stop();
    m_http.open(dockyard::inspectPath("container", containerId).replace("/json", "/stats?stream=1"));
}

void StatsFeed::stop()
{
    m_http.close();
    m_buffer.clear();
    m_cpuHistory.clear();
    m_memoryHistory.clear();
    m_memory.clear();
    emit changed();
}

void StatsFeed::read(const QByteArray &bytes)
{
    m_buffer.append(bytes);
    for (const QJsonObject &sample : dockyard::takeJsonLines(m_buffer)) {
        const dockyard::ContainerStats stats = dockyard::parseStats(sample);
        m_cpuHistory.append(stats.cpuPercent);
        m_memoryHistory.append(double(stats.memoryUsed));
        if (m_cpuHistory.size() > kHistory) {
            m_cpuHistory.removeFirst();
            m_memoryHistory.removeFirst();
        }
        const QLocale locale;
        m_memory = stats.memoryLimit > 0
            ? QStringLiteral("%1 of %2").arg(locale.formattedDataSize(stats.memoryUsed), locale.formattedDataSize(stats.memoryLimit))
            : locale.formattedDataSize(stats.memoryUsed);
    }
    emit changed();
}
