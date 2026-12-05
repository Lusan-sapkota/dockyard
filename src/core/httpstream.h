#pragma once

#include <QJsonObject>
#include <QLocalSocket>

namespace dockyard {

// Removes every complete line from buffer and returns the ones that are JSON objects.
QList<QJsonObject> takeJsonLines(QByteArray &buffer);

// One streaming GET over the Docker socket that hands over body bytes as they arrive.
class HttpStream : public QObject
{
    Q_OBJECT
public:
    // An empty socketPath follows DOCKER_HOST each time the stream opens.
    explicit HttpStream(QString socketPath = {}, QObject *parent = nullptr);
    ~HttpStream() override;

    void open(const QString &path);
    // Stops the stream without emitting closed.
    void close();
    bool isActive() const { return m_active; }

signals:
    void opened();
    void data(const QByteArray &bytes);
    void failed(const QString &message);
    void closed();

private:
    void readData();
    bool readHeader();
    void readChunks();
    void ended();
    QString socketPath() const;

    QString m_socketPath;
    QString m_path;
    QLocalSocket m_socket;
    QByteArray m_buffer;
    int m_status = 0;
    bool m_chunked = false;
    bool m_active = false;
};

}
