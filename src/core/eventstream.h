#pragma once

#include <QJsonObject>
#include <QTimer>

#include "httpstream.h"

namespace dockyard {

// Keeps one GET /events connection open and reconnects with backoff when it drops.
class EventStream : public QObject
{
    Q_OBJECT
public:
    explicit EventStream(QString socketPath = {}, QObject *parent = nullptr);

    void start();

signals:
    void connected();
    void dropped();
    void event(const QJsonObject &event);

private:
    void readLines(const QByteArray &bytes);
    void closed();

    HttpStream m_http;
    QTimer m_retry;
    QByteArray m_payload;
    bool m_live = false;
    int m_delay = 1000;
};

}
