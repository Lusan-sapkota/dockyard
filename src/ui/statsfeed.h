#pragma once

#include <QObject>
#include <QVariantList>

#include "dockerclient.h"
#include "httpstream.h"

// Streams CPU and memory use of one running container and keeps a short history for the sparklines.
class StatsFeed : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool ready READ ready NOTIFY changed)
    Q_PROPERTY(double cpu READ cpu NOTIFY changed)
    Q_PROPERTY(QString memory READ memory NOTIFY changed)
    Q_PROPERTY(QVariantList cpuHistory READ cpuHistory NOTIFY changed)
    Q_PROPERTY(QVariantList memoryHistory READ memoryHistory NOTIFY changed)
public:
    explicit StatsFeed(QString socketPath = dockyard::DockerClient::defaultSocketPath(), QObject *parent = nullptr);

    bool ready() const { return !m_memoryHistory.isEmpty(); }
    double cpu() const { return m_cpuHistory.isEmpty() ? 0 : m_cpuHistory.last().toDouble(); }
    QString memory() const { return m_memory; }
    QVariantList cpuHistory() const { return m_cpuHistory; }
    QVariantList memoryHistory() const { return m_memoryHistory; }

    void start(const QString &containerId);
    void stop();

signals:
    void changed();

private:
    void read(const QByteArray &bytes);

    dockyard::HttpStream m_http;
    QByteArray m_buffer;
    QString m_memory;
    QVariantList m_cpuHistory;
    QVariantList m_memoryHistory;
};
