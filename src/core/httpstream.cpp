#include "httpstream.h"

#include <QJsonDocument>

#include "dockerclient.h"
#include "httpresponse.h"

namespace dockyard {

QList<QJsonObject> takeJsonLines(QByteArray &buffer)
{
    QList<QJsonObject> objects;
    int newline;
    while ((newline = buffer.indexOf('\n')) >= 0) {
        const QJsonDocument doc = QJsonDocument::fromJson(buffer.left(newline));
        buffer.remove(0, newline + 1);
        if (doc.isObject())
            objects.append(doc.object());
    }
    return objects;
}

HttpStream::HttpStream(QString socketPath, QObject *parent)
    : QObject(parent), m_socketPath(std::move(socketPath))
{
    connect(&m_socket, &QLocalSocket::connected, this, [this] {
        m_socket.write("GET " + m_path.toUtf8() + " HTTP/1.1\r\nHost: docker\r\n\r\n");
    });
    connect(&m_socket, &QLocalSocket::readyRead, this, &HttpStream::readData);
    connect(&m_socket, &QLocalSocket::disconnected, this, &HttpStream::ended);
    connect(&m_socket, &QLocalSocket::errorOccurred, this, &HttpStream::ended);
}

HttpStream::~HttpStream()
{
    // The socket emits disconnected while it is destroyed, after other members are gone.
    disconnect(&m_socket, nullptr, this, nullptr);
}

QString HttpStream::socketPath() const
{
    return m_socketPath.isEmpty() ? DockerClient::defaultSocketPath() : m_socketPath;
}

void HttpStream::open(const QString &path)
{
    close();
    m_path = path;
    m_buffer.clear();
    m_status = 0;
    m_active = true;
    m_socket.connectToServer(socketPath());
}

void HttpStream::close()
{
    m_active = false;
    m_socket.abort();
}

void HttpStream::readData()
{
    m_buffer.append(m_socket.readAll());
    if ((m_status == 0 && !readHeader()) || m_status != 200)
        return;
    if (m_chunked) {
        readChunks();
    } else if (!m_buffer.isEmpty()) {
        emit data(m_buffer);
        m_buffer.clear();
    }
}

bool HttpStream::readHeader()
{
    const int split = m_buffer.indexOf("\r\n\r\n");
    if (split < 0)
        return false;
    const QByteArray head = m_buffer.left(split);
    m_status = head.split('\n').first().split(' ').value(1).toInt();
    if (m_status != 200)
        return false;
    m_chunked = head.toLower().contains("transfer-encoding: chunked");
    m_buffer.remove(0, split + 4);
    emit opened();
    return true;
}

void HttpStream::readChunks()
{
    QByteArray payload;
    while (true) {
        const int eol = m_buffer.indexOf("\r\n");
        if (eol < 0)
            break;
        const int size = m_buffer.left(eol).split(';').first().toInt(nullptr, 16);
        const int end = eol + 2 + size + 2;
        if (m_buffer.size() < end)
            break;
        payload.append(m_buffer.mid(eol + 2, size));
        m_buffer.remove(0, end);
    }
    if (!payload.isEmpty())
        emit data(payload);
}

void HttpStream::ended()
{
    if (!m_active || m_socket.state() == QLocalSocket::ConnectedState)
        return;
    if (m_socket.bytesAvailable() > 0)
        readData();
    m_active = false;
    if (m_status == 0)
        emit failed(QStringLiteral("Cannot reach the Docker daemon at %1.").arg(socketPath()));
    else if (m_status != 200)
        emit failed(errorMessage(parseHttpResponse(m_buffer)));
    emit closed();
}

}
