#include "resource.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLocale>

namespace dockyard {

static QString shortId(QString id)
{
    return id.remove("sha256:").left(12);
}

static Row imageRow(const QJsonObject &o)
{
    const QString tag = o["RepoTags"].toArray().first().toString();
    const bool dangling = tag.isEmpty() || tag == "<none>:<none>";
    return {dangling ? QStringLiteral("Untagged") : tag, shortId(o["Id"].toString()),
            QLocale().formattedDataSize(o["Size"].toInteger()), o["Id"].toString()};
}

static Row volumeRow(const QJsonObject &o)
{
    return {o["Name"].toString(), o["Mountpoint"].toString(), o["Driver"].toString(), o["Name"].toString(),
            o["Labels"].toObject()["com.docker.compose.project"].toString()};
}

static Row networkRow(const QJsonObject &o)
{
    return {o["Name"].toString(), shortId(o["Id"].toString()),
            o["Driver"].toString() + " / " + o["Scope"].toString(), o["Id"].toString()};
}

QString resourcePath(Resource kind)
{
    switch (kind) {
    case Resource::Images: return QStringLiteral("/images/json");
    case Resource::Volumes: return QStringLiteral("/volumes");
    case Resource::Networks: return QStringLiteral("/networks");
    }
    return {};
}

QList<Row> parseRows(Resource kind, const QByteArray &json)
{
    const QJsonDocument doc = QJsonDocument::fromJson(json);
    const QJsonArray items = kind == Resource::Volumes ? doc.object()["Volumes"].toArray() : doc.array();
    QList<Row> rows;
    for (const QJsonValue &item : items) {
        const QJsonObject o = item.toObject();
        rows.append(kind == Resource::Images ? imageRow(o) : kind == Resource::Volumes ? volumeRow(o) : networkRow(o));
    }
    return rows;
}

}
