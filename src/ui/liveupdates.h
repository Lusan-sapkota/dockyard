#pragma once

#include <QHash>
#include <QTimer>
#include <functional>

#include "dockerclient.h"
#include "eventstream.h"

// Turns Docker events into debounced refreshes, one per event type.
class LiveUpdates : public QObject
{
    Q_OBJECT
public:
    explicit LiveUpdates(QString socketPath = dockyard::DockerClient::defaultSocketPath(), QObject *parent = nullptr);

    void watch(const QString &type, std::function<void()> refresh);
    void start() { m_stream.start(); }

signals:
    // Emitted when the stream connects or drops, since events may have been missed.
    void resync();
    void event(const QString &type, const QString &action, const QString &id, const QVariantMap &attributes, qint64 timeNano);

private:
    void handle(const QJsonObject &event);

    dockyard::EventStream m_stream;
    QHash<QString, QTimer *> m_timers;
};
