#include "dockercontext.h"

#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>

namespace dockyard {

static QJsonObject readJson(const QString &path)
{
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? QJsonDocument::fromJson(file.readAll()).object() : QJsonObject();
}

// Read once, before useContext changes it, so the default context keeps what the user started with.
static QString originalHost()
{
    static const QString host = qEnvironmentVariable("DOCKER_HOST");
    return host;
}

QString dockerConfigDir()
{
    const QString fromEnv = qEnvironmentVariable("DOCKER_CONFIG");
    return fromEnv.isEmpty() ? QDir::homePath() + "/.docker" : fromEnv;
}

QList<DockerContext> listContexts(const QString &configDir)
{
    const QString host = originalHost();
    QList<DockerContext> contexts{{"default", host.startsWith("unix://") ? host.mid(7) : QStringLiteral("/var/run/docker.sock")}};
    const QDir meta(configDir + "/contexts/meta");
    for (const QString &dir : meta.entryList(QDir::Dirs | QDir::NoDotAndDotDot)) {
        const QJsonObject o = readJson(meta.filePath(dir + "/meta.json"));
        const QString endpoint = o["Endpoints"]["docker"]["Host"].toString();
        if (endpoint.startsWith("unix://") && o["Name"].toString() != "default")
            contexts.append({o["Name"].toString(), endpoint.mid(7)});
    }
    return contexts;
}

QString currentContext(const QString &configDir)
{
    const QString name = readJson(configDir + "/config.json")["currentContext"].toString();
    return name.isEmpty() ? QStringLiteral("default") : name;
}

void useContext(const QString &name, const QString &configDir)
{
    const QList<DockerContext> contexts = listContexts(configDir);
    QString socket = contexts.first().socketPath;
    for (const DockerContext &context : contexts) {
        if (context.name == name)
            socket = context.socketPath;
    }
    qputenv("DOCKER_HOST", ("unix://" + socket).toUtf8());
}

}
