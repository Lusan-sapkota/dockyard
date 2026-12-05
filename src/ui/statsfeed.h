#pragma once

#include <QObject>
#include <QTimer>
#include <QVariantList>

#include <map>
#include <memory>

#include "httpstream.h"
#include "stats.h"

// Streams CPU and memory of one or more running containers, summed, with a short history for the sparklines.
class StatsFeed : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool ready READ ready NOTIFY changed)
    Q_PROPERTY(double cpu READ cpu NOTIFY changed)
    Q_PROPERTY(QString memory READ memory NOTIFY changed)
    Q_PROPERTY(QVariantList cpuHistory READ cpuHistory NOTIFY changed)
    Q_PROPERTY(QVariantList memoryHistory READ memoryHistory NOTIFY changed)
    Q_PROPERTY(bool watching READ watching WRITE setWatching NOTIFY watchingChanged)
public:
    explicit StatsFeed(QString socketPath = {}, QObject *parent = nullptr);

    bool ready() const { return !m_memoryHistory.isEmpty(); }
    double cpu() const { return m_cpuHistory.isEmpty() ? 0 : m_cpuHistory.last().toDouble(); }
    QString memory() const { return m_memory; }
    QVariantList cpuHistory() const { return m_cpuHistory; }
    QVariantList memoryHistory() const { return m_memoryHistory; }
    bool watching() const { return m_watching; }
    void setWatching(bool watching);

    void start(const QString &containerId) { setContainers({containerId}); }
    void setContainers(const QStringList &ids);
    void stop();

signals:
    void changed();
    void watchingChanged();

private:
    struct Source
    {
        explicit Source(const QString &socketPath) : http(socketPath) {}
        dockyard::HttpStream http;
        QByteArray buffer;
        dockyard::ContainerStats latest;
        bool seen = false;
    };

    void open(const QString &id, Source &source);
    void sample();

    QString m_socketPath;
    std::map<QString, std::unique_ptr<Source>> m_sources;
    QTimer m_tick;
    bool m_watching = true;
    QString m_memory;
    QVariantList m_cpuHistory;
    QVariantList m_memoryHistory;
};
