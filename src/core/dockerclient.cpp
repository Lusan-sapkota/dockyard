#include "dockerclient.h"

#include <QLocalSocket>
#include <memory>

#include "httpresponse.h"

namespace dockyard {

DockerClient::DockerClient(QString socketPath, QObject *parent)
    : QObject(parent), m_socketPath(std::move(socketPath))
{
}

QString DockerClient::defaultSocketPath()
{
    const QString host = qEnvironmentVariable("DOCKER_HOST");
    return host.startsWith("unix://") ? host.mid(7) : QStringLiteral("/var/run/docker.sock");
}

void DockerClient::listContainers()
{
    auto *socket = new QLocalSocket(this);
    auto buffer = std::make_shared<QByteArray>();

    connect(socket, &QLocalSocket::connected, socket, [socket] {
        socket->write("GET /containers/json?all=1 HTTP/1.1\r\nHost: docker\r\nConnection: close\r\n\r\n");
    });
    connect(socket, &QLocalSocket::readyRead, socket, [socket, buffer] { buffer->append(socket->readAll()); });
    connect(socket, &QLocalSocket::disconnected, this, [this, socket, buffer] {
        const HttpResponse response = parseHttpResponse(*buffer);
        if (response.valid && response.status == 200)
            emit containersReady(parseContainers(response.body));
        else
            emit failed(QStringLiteral("Docker returned an unexpected response."));
        socket->deleteLater();
    });
    connect(socket, &QLocalSocket::errorOccurred, this, [this, socket](QLocalSocket::LocalSocketError error) {
        if (error == QLocalSocket::PeerClosedError)
            return;
        emit failed(QStringLiteral("Cannot reach the Docker daemon at %1.").arg(m_socketPath));
        socket->deleteLater();
    });

    socket->connectToServer(m_socketPath);
}

}
