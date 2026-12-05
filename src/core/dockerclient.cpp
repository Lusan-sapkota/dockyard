#include "dockerclient.h"

#include <QLocalSocket>
#include <memory>

#include "details.h"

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
    get("/containers/json?all=1", [this](const HttpResponse &r) { emit containersReady(parseContainers(r.body)); });
}

void DockerClient::fetch(Resource kind)
{
    get(resourcePath(kind), [this, kind](const HttpResponse &r) { emit rowsReady(kind, parseRows(kind, r.body)); });
}

void DockerClient::inspect(const QString &kind, const QString &id)
{
    get(inspectPath(kind, id), [this, id](const HttpResponse &r) { emit inspected(id, r.body); });
}

void DockerClient::logs(const QString &containerId, int tail)
{
    const QString path = inspectPath("container", containerId).replace("/json", "/logs?stdout=1&stderr=1&tail=" + QString::number(tail));
    get(path, [this, containerId](const HttpResponse &r) { emit logsReady(containerId, demuxLogs(r.body)); });
}

void DockerClient::get(const QString &path, std::function<void(const HttpResponse &)> done)
{
    auto *socket = new QLocalSocket(this);
    auto buffer = std::make_shared<QByteArray>();

    connect(socket, &QLocalSocket::connected, socket, [socket, path] {
        socket->write("GET " + path.toUtf8() + " HTTP/1.1\r\nHost: docker\r\nConnection: close\r\n\r\n");
    });
    connect(socket, &QLocalSocket::readyRead, socket, [socket, buffer] { buffer->append(socket->readAll()); });
    connect(socket, &QLocalSocket::disconnected, this, [this, socket, buffer, done] {
        const HttpResponse response = parseHttpResponse(*buffer);
        if (response.valid && response.status == 200)
            done(response);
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
