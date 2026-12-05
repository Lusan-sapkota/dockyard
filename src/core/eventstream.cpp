#include "eventstream.h"

#include <QJsonDocument>
#include <QUrl>

namespace dockyard {

static const int kMaxDelay = 30000;

EventStream::EventStream(QString socketPath, QObject *parent)
    : QObject(parent), m_socketPath(std::move(socketPath))
{
    m_retry.setSingleShot(true);
    connect(&m_retry, &QTimer::timeout, this, &EventStream::connectNow);
    connect(&m_socket, &QLocalSocket::connected, this, [this] {
        const QByteArray filters = QUrl::toPercentEncoding(R"({"type":["container","image","volume","network"]})");
        m_socket.write("GET /events?filters=" + filters + " HTTP/1.1\r\nHost: docker\r\n\r\n");
    });
    connect(&m_socket, &QLocalSocket::readyRead, this, &EventStream::readData);
    connect(&m_socket, &QLocalSocket::disconnected, this, &EventStream::closed);
    connect(&m_socket, &QLocalSocket::errorOccurred, this, &EventStream::closed);
}

EventStream::~EventStream()
{
    // The socket emits disconnected while it is destroyed, after the retry timer is gone.
    disconnect(&m_socket, nullptr, this, nullptr);
}

void EventStream::start()
{
    connectNow();
}

void EventStream::connectNow()
{
    m_buffer.clear();
    m_payload.clear();
    m_live = false;
    m_socket.connectToServer(m_socketPath);
}

void EventStream::readData()
{
    m_buffer.append(m_socket.readAll());
    if (!m_live && !readHeader())
        return;
    if (m_chunked) {
        readChunks();
    } else {
        m_payload.append(m_buffer);
        m_buffer.clear();
    }
    emitLines();
}

bool EventStream::readHeader()
{
    const int split = m_buffer.indexOf("\r\n\r\n");
    if (split < 0)
        return false;
    const QByteArray head = m_buffer.left(split);
    if (head.split('\n').first().split(' ').value(1) != "200") {
        m_socket.abort();
        return false;
    }
    m_chunked = head.toLower().contains("transfer-encoding: chunked");
    m_buffer.remove(0, split + 4);
    m_live = true;
    m_delay = 1000;
    emit connected();
    return true;
}

void EventStream::readChunks()
{
    while (true) {
        const int eol = m_buffer.indexOf("\r\n");
        if (eol < 0)
            return;
        const int size = m_buffer.left(eol).split(';').first().toInt(nullptr, 16);
        const int end = eol + 2 + size + 2;
        if (m_buffer.size() < end)
            return;
        m_payload.append(m_buffer.mid(eol + 2, size));
        m_buffer.remove(0, end);
    }
}

void EventStream::emitLines()
{
    int newline;
    while ((newline = m_payload.indexOf('\n')) >= 0) {
        const QJsonDocument doc = QJsonDocument::fromJson(m_payload.left(newline));
        m_payload.remove(0, newline + 1);
        if (doc.isObject())
            emit event(doc.object());
    }
}

void EventStream::closed()
{
    if (m_socket.state() == QLocalSocket::ConnectedState || m_retry.isActive())
        return;
    if (m_socket.bytesAvailable() > 0)
        readData();
    if (m_live) {
        m_live = false;
        emit dropped();
    }
    m_retry.start(m_delay);
    m_delay = qMin(m_delay * 2, kMaxDelay);
}

}
