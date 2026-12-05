#include "httpresponse.h"

#include <QJsonDocument>
#include <QJsonValue>
#include <QList>

namespace dockyard {

static QByteArray decodeChunked(const QByteArray &data)
{
    QByteArray out;
    int pos = 0;
    while (true) {
        const int eol = data.indexOf("\r\n", pos);
        if (eol < 0)
            break;
        const int size = data.mid(pos, eol - pos).split(';').first().toInt(nullptr, 16);
        if (size == 0)
            break;
        out.append(data.mid(eol + 2, size));
        pos = eol + 2 + size + 2;
    }
    return out;
}

HttpResponse parseHttpResponse(const QByteArray &raw)
{
    const int split = raw.indexOf("\r\n\r\n");
    if (split < 0)
        return {};
    const QByteArray head = raw.left(split);
    const QList<QByteArray> parts = head.split('\n').first().trimmed().split(' ');
    if (parts.size() < 2)
        return {};
    const QByteArray body = raw.mid(split + 4);
    const bool chunked = head.toLower().contains("transfer-encoding: chunked");
    return {true, parts[1].toInt(), chunked ? decodeChunked(body) : body};
}

QString errorMessage(const HttpResponse &response)
{
    const QString message = QJsonDocument::fromJson(response.body)["message"].toString();
    return message.isEmpty() ? QStringLiteral("Docker returned an unexpected response.") : message;
}

}
