#include "details.h"

#include <QDateTime>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLocale>
#include <QStringList>
#include <QUrl>

#include "composeproject.h"

namespace dockyard {

static QString when(const QJsonValue &value)
{
    const QDateTime time = QDateTime::fromString(value.toString(), Qt::ISODateWithMs);
    return time.isValid() ? QLocale().toString(time.toLocalTime(), QLocale::ShortFormat) : value.toString();
}

static QString joined(const QJsonValue &value, const QString &separator = " ")
{
    QStringList parts;
    for (const QJsonValue &item : value.toArray())
        parts.append(item.toString());
    return parts.join(separator);
}

static QString ports(const QJsonObject &bindings)
{
    QStringList lines;
    for (auto it = bindings.begin(); it != bindings.end(); ++it) {
        const QJsonArray hosts = it.value().toArray();
        if (hosts.isEmpty())
            lines.append(it.key());
        for (const QJsonValue &host : hosts)
            lines.append(host["HostPort"].toString() + " -> " + it.key());
    }
    lines.removeDuplicates();
    return lines.join("\n");
}

static QList<Fact> containerFacts(const QJsonObject &o)
{
    QStringList mounts;
    for (const QJsonValue &m : o["Mounts"].toArray())
        mounts.append((m["Name"].toString().isEmpty() ? m["Source"].toString() : m["Name"].toString()) + " -> " + m["Destination"].toString());
    const QJsonObject config = o["Config"].toObject();
    return {{"Status", o["State"]["Status"].toString()},
            {"Image", config["Image"].toString()},
            {"Created", when(o["Created"])},
            {"Command", (o["Path"].toString() + " " + joined(o["Args"])).trimmed()},
            {"Ports", ports(o["NetworkSettings"]["Ports"].toObject())},
            {"Mounts", mounts.join("\n")},
            {"Networks", o["NetworkSettings"]["Networks"].toObject().keys().join(", ")},
            {"Restart policy", o["HostConfig"]["RestartPolicy"]["Name"].toString()},
            {"Compose project", config["Labels"]["com.docker.compose.project"].toString()}};
}

static QList<Fact> imageFacts(const QJsonObject &o)
{
    const QJsonObject config = o["Config"].toObject();
    const QString tags = joined(o["RepoTags"], "\n");
    return {{"Tags", tags.isEmpty() ? QStringLiteral("Untagged") : tags},
            {"ID", o["Id"].toString().remove("sha256:").left(12)},
            {"Created", when(o["Created"])},
            {"Size", QLocale().formattedDataSize(o["Size"].toInteger())},
            {"Platform", o["Os"].toString() + "/" + o["Architecture"].toString()},
            {"Command", (joined(config["Entrypoint"]) + " " + joined(config["Cmd"])).trimmed()},
            {"Exposed ports", config["ExposedPorts"].toObject().keys().join(", ")},
            {"Layers", QString::number(o["RootFS"]["Layers"].toArray().size())}};
}

static QList<Fact> volumeFacts(const QJsonObject &o)
{
    return {{"Driver", o["Driver"].toString()},
            {"Mountpoint", o["Mountpoint"].toString()},
            {"Created", when(o["CreatedAt"])},
            {"Scope", o["Scope"].toString()},
            {"Compose project", o["Labels"]["com.docker.compose.project"].toString()}};
}

static QList<Fact> networkFacts(const QJsonObject &o)
{
    QStringList subnets, gateways, members;
    for (const QJsonValue &c : o["IPAM"]["Config"].toArray()) {
        subnets.append(c["Subnet"].toString());
        if (!c["Gateway"].toString().isEmpty())
            gateways.append(c["Gateway"].toString());
    }
    for (const QJsonValue &c : o["Containers"].toObject())
        members.append(c["Name"].toString());
    return {{"Driver", o["Driver"].toString()},
            {"Scope", o["Scope"].toString()},
            {"Created", when(o["Created"])},
            {"Subnet", subnets.join(", ")},
            {"Gateway", gateways.join(", ")},
            {"Internal", o["Internal"].toBool() ? "Yes" : "No"},
            {"Containers", members.join("\n")}};
}

QList<Fact> composeFacts(const QString &dir, const QByteArray &containersJson)
{
    QStringList services;
    int running = 0;
    const QJsonArray containers = QJsonDocument::fromJson(containersJson).array();
    for (const QJsonValue &c : containers) {
        const QString state = c["State"].toString();
        running += state == "running";
        const QString name = c["Names"].toArray().first().toString().mid(1);
        services.append(c["Labels"]["com.docker.compose.service"].toString() + "  " + state + "  (" + name + ")");
    }
    services.sort();
    const QString file = findComposeFile(dir);
    QList<Fact> facts = {{"Folder", dir},
                         {"Compose file", file.isEmpty() ? QStringLiteral("Not found") : file},
                         {"Running", QString("%1 of %2 containers").arg(running).arg(containers.size())},
                         {"Services", services.join("\n")}};
    facts.removeIf([](const Fact &f) { return f.value.trimmed().isEmpty(); });
    return facts;
}

QString inspectPath(const QString &kind, const QString &id)
{
    const QString safe = QString::fromUtf8(QUrl::toPercentEncoding(id));
    if (kind == "container") return "/containers/" + safe + "/json";
    if (kind == "image") return "/images/" + safe + "/json";
    if (kind == "volume") return "/volumes/" + safe;
    return "/networks/" + safe;
}

QList<Fact> summarize(const QString &kind, const QByteArray &json)
{
    const QJsonObject o = QJsonDocument::fromJson(json).object();
    QList<Fact> facts = kind == "container" ? containerFacts(o) : kind == "image" ? imageFacts(o)
                      : kind == "volume" ? volumeFacts(o) : networkFacts(o);
    facts.removeIf([](const Fact &f) { return f.value.trimmed().isEmpty(); });
    return facts;
}

QString demuxLogs(const QByteArray &raw)
{
    // Containers without a TTY send frames with an 8 byte header: stream, three zero bytes, big endian size.
    const bool framed = raw.size() >= 8 && quint8(raw[0]) <= 2 && raw[1] == 0 && raw[2] == 0 && raw[3] == 0;
    if (!framed)
        return QString::fromUtf8(raw);
    QByteArray out;
    qsizetype pos = 0;
    while (pos + 8 <= raw.size()) {
        const quint32 size = (quint8(raw[pos + 4]) << 24) | (quint8(raw[pos + 5]) << 16) | (quint8(raw[pos + 6]) << 8) | quint8(raw[pos + 7]);
        out.append(raw.mid(pos + 8, size));
        pos += 8 + size;
    }
    return QString::fromUtf8(out);
}

QString keepTail(const QString &text, qsizetype maxChars)
{
    if (text.size() <= maxChars)
        return text;
    const QString tail = text.right(maxChars);
    return QStringLiteral("Older lines are hidden. Showing the last part of the log.\n") + tail.mid(tail.indexOf('\n') + 1);
}

}
