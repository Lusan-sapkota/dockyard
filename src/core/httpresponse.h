#pragma once

#include <QByteArray>

namespace dockyard {

struct HttpResponse {
    bool valid = false;
    int status = 0;
    QByteArray body;
};

HttpResponse parseHttpResponse(const QByteArray &raw);

}
