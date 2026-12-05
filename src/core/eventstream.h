#pragma once

#include <QJsonObject>
#include <QLocalSocket>
#include <QTimer>

namespace dockyard {

// Keeps one GET /events connection open and reconnects with backoff when it drops.
class EventStream : public QObject
{
    Q_OBJECT
public:
    explicit EventStream(QString socketPath, QObject *parent = nullptr);
    ~EventStream() override;

    void start();

signals:
    void connected();
    void dropped();
    void event(const QJsonObject &event);

private:
    void connectNow();
    void readData();
    bool readHeader();
    void readChunks();
    void emitLines();
    void closed();

    QString m_socketPath;
    QLocalSocket m_socket;
    QTimer m_retry;
    QByteArray m_buffer;
    QByteArray m_payload;
    bool m_live = false;
    bool m_chunked = false;
    int m_delay = 1000;
};

}
