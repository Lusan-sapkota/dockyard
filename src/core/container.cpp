#include "container.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

namespace dockyard {

QList<Container> parseContainers(const QByteArray &json)
{
    QList<Container> result;
    for (const QJsonValue &value : QJsonDocument::fromJson(json).array()) {
        const QJsonObject o = value.toObject();
        const QString name = o["Names"].toArray().first().toString();
        const QJsonObject labels = o["Labels"].toObject();
        result.append({o["Id"].toString().left(12), name.startsWith('/') ? name.mid(1) : name,
                       o["Image"].toString(), o["State"].toString(), o["Status"].toString(),
                       labels["com.docker.compose.project.working_dir"].toString(),
                       labels["com.docker.compose.project"].toString()});
    }
    return result;
}

}
