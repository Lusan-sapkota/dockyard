#pragma once

#include <QLocalSocket>

namespace dockyard {

// One streaming GET over the Docker socket that hands over body bytes as they arrive.
class HttpStream : public QObject
{
    Q_OBJECT
public:
    explicit HttpStream(QString socketPath, QObject *parent = nullptr);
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

    QString m_socketPath;
    QString m_path;
    QLocalSocket m_socket;
    QByteArray m_buffer;
    int m_status = 0;
    bool m_chunked = false;
    bool m_active = false;
};

}
