#include "prune.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

namespace dockyard {

static bool untagged(const QJsonObject &image)
{
    const QJsonArray tags = image["RepoTags"].toArray();
    return tags.isEmpty() || (tags.size() == 1 && tags.first().toString() == "<none>:<none>");
}

static void add(PrunePlan &plan, const QString &name, qint64 bytes)
{
    plan.count++;
    plan.bytes += qMax<qint64>(0, bytes);
    plan.names.append(name);
}

bool isPrunable(const QString &kind)
{
    return kind == "images" || kind == "containers" || kind == "volumes";
}

PrunePlan planPrune(const QString &kind, const QByteArray &diskUsageJson)
{
    const QJsonObject df = QJsonDocument::fromJson(diskUsageJson).object();
    PrunePlan plan;
    if (kind == "images") {
        for (const QJsonValue &v : df["Images"].toArray()) {
            const QJsonObject o = v.toObject();
            // Shared layers stay on disk for other images, so only the unique part is freed.
            const qint64 shared = qMax<qint64>(0, o["SharedSize"].toInteger());
            if (untagged(o) && o["Containers"].toInteger() <= 0)
                add(plan, o["Id"].toString().remove("sha256:").left(12), o["Size"].toInteger() - shared);
        }
    } else if (kind == "containers") {
        for (const QJsonValue &v : df["Containers"].toArray()) {
            const QJsonObject o = v.toObject();
            const QString state = o["State"].toString();
            if (state == "exited" || state == "created" || state == "dead")
                add(plan, o["Names"].toArray().first().toString().mid(1), o["SizeRw"].toInteger());
        }
    } else if (kind == "volumes") {
        for (const QJsonValue &v : df["Volumes"].toArray()) {
            const QJsonObject o = v.toObject();
            const QJsonObject usage = o["UsageData"].toObject();
            // Like docker volume prune, only anonymous volumes go, named ones are kept.
            if (usage["RefCount"].toInteger() == 0 && o["Labels"].toObject().contains("com.docker.volume.anonymous"))
                add(plan, o["Name"].toString().left(12), usage["Size"].toInteger());
        }
    }
    return plan;
}

}
