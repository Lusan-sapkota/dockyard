#pragma once

#include <QByteArray>
#include <QList>
#include <QString>

namespace dockyard {

enum class Resource { Images, Volumes, Networks };

struct Row {
    QString title;
    QString subtitle;
    QString detail;
    QString id;
};

QString resourcePath(Resource kind);
QList<Row> parseRows(Resource kind, const QByteArray &json);

}
