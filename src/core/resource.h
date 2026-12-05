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
    // The compose project a volume belongs to, from its com.docker.compose.project label.
    QString project = {};
};

QString resourcePath(Resource kind);
QList<Row> parseRows(Resource kind, const QByteArray &json);

}
