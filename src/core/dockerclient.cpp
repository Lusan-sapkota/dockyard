#include "dockerclient.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLocalSocket>
#include <QUrl>
#include <memory>

#include "details.h"

namespace dockyard {

static QString errorMessage(const HttpResponse &response)
{
    const QString message = QJsonDocument::fromJson(response.body)["message"].toString();
    return message.isEmpty() ? QStringLiteral("Docker returned an unexpected response.") : message;
}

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

void DockerClient::composeContainers(const QString &dir)
{
    const QJsonObject filter{{"label", QJsonArray{"com.docker.compose.project.working_dir=" + dir}}};
    const QByteArray json = QJsonDocument(filter).toJson(QJsonDocument::Compact);
    const QString path = "/containers/json?all=1&filters=" + QString::fromUtf8(QUrl::toPercentEncoding(json));
    get(path, [this, dir](const HttpResponse &r) { emit inspected(dir, r.body); });
}

void DockerClient::act(const QString &containerId, const QString &action)
{
    const QString base = inspectPath("container", containerId).chopped(5);
    const auto done = [this, containerId, action](const HttpResponse &) { emit acted(containerId, action); };
    if (action == "remove")
        request("DELETE", base + "?force=1", done);
    else
        request("POST", base + "/" + action, done);
}

void DockerClient::get(const QString &path, std::function<void(const HttpResponse &)> done)
{
    request("GET", path, std::move(done));
}

void DockerClient::request(const QByteArray &method, const QString &path, std::function<void(const HttpResponse &)> done)
{
    auto *socket = new QLocalSocket(this);
    auto buffer = std::make_shared<QByteArray>();

    connect(socket, &QLocalSocket::connected, socket, [socket, method, path] {
        socket->write(method + " " + path.toUtf8() + " HTTP/1.1\r\nHost: docker\r\nContent-Length: 0\r\nConnection: close\r\n\r\n");
    });
    connect(socket, &QLocalSocket::readyRead, socket, [socket, buffer] { buffer->append(socket->readAll()); });
    connect(socket, &QLocalSocket::disconnected, this, [this, socket, buffer, done] {
        buffer->append(socket->readAll());
        const HttpResponse response = parseHttpResponse(*buffer);
        // 304 means the container was already in the requested state.
        if (response.valid && ((response.status >= 200 && response.status < 300) || response.status == 304))
            done(response);
        else
            emit failed(errorMessage(response));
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
