#pragma once

#include <QByteArray>
#include <QString>

namespace dockyard {

struct HttpResponse {
    bool valid = false;
    int status = 0;
    QByteArray body;
};

HttpResponse parseHttpResponse(const QByteArray &raw);
// Docker's own message from an error body, or a generic one.
QString errorMessage(const HttpResponse &response);

}
