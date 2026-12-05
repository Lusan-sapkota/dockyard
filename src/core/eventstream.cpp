#include "eventstream.h"

#include <QJsonDocument>
#include <QUrl>

namespace dockyard {

static const int kMaxDelay = 30000;

EventStream::EventStream(QString socketPath, QObject *parent)
    : QObject(parent), m_http(std::move(socketPath))
{
    m_retry.setSingleShot(true);
    connect(&m_retry, &QTimer::timeout, this, &EventStream::start);
    connect(&m_http, &HttpStream::opened, this, [this] {
        m_live = true;
        m_delay = 1000;
        emit connected();
    });
    connect(&m_http, &HttpStream::data, this, &EventStream::readLines);
    connect(&m_http, &HttpStream::closed, this, &EventStream::closed);
}

void EventStream::start()
{
    m_payload.clear();
    const QByteArray filters = QUrl::toPercentEncoding(R"({"type":["container","image","volume","network"]})");
    m_http.open("/events?filters=" + QString::fromUtf8(filters));
}

void EventStream::readLines(const QByteArray &bytes)
{
    m_payload.append(bytes);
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
    if (m_live) {
        m_live = false;
        emit dropped();
    }
    m_retry.start(m_delay);
    m_delay = qMin(m_delay * 2, kMaxDelay);
}

}
