#pragma once

#include <QList>
#include <QString>

namespace dockyard {

struct DockerContext {
    QString name;
    QString socketPath;
};

// $DOCKER_CONFIG, else ~/.docker.
QString dockerConfigDir();
// The default context first, then every context in configDir/contexts that talks over a unix socket.
QList<DockerContext> listContexts(const QString &configDir = dockerConfigDir());
// The context the docker command uses, from config.json, else default.
QString currentContext(const QString &configDir = dockerConfigDir());
// Points DOCKER_HOST at the socket of context name, so this app and the docker commands it runs use it.
void useContext(const QString &name, const QString &configDir = dockerConfigDir());

}
