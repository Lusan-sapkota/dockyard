#pragma once

#include <QObject>
#include <functional>

#include "container.h"
#include "httpresponse.h"
#include "resource.h"

namespace dockyard {

class DockerClient : public QObject
{
    Q_OBJECT
public:
    // An empty socketPath follows DOCKER_HOST at every request, so a context switch reaches every client.
    explicit DockerClient(QString socketPath = {}, QObject *parent = nullptr);

    static QString defaultSocketPath();
    void listContainers();
    void fetch(Resource kind);
    void inspect(const QString &kind, const QString &id);
    void composeContainers(const QString &dir);
    // action is start, stop, restart, pause, unpause, kill or remove.
    void act(const QString &containerId, const QString &action);
    void diskUsage();
    // kind is images, containers or volumes.
    void prune(const QString &kind);

signals:
    void containersReady(const QList<dockyard::Container> &containers);
    void rowsReady(dockyard::Resource kind, const QList<dockyard::Row> &rows);
    void inspected(const QString &id, const QByteArray &json);
    void acted(const QString &id, const QString &action);
    void diskUsageReady(const QByteArray &json);
    void pruned(const QString &kind, qint64 reclaimed);
    void failed(const QString &message);

private:
    void get(const QString &path, std::function<void(const HttpResponse &)> done);
    void request(const QByteArray &method, const QString &path, std::function<void(const HttpResponse &)> done);

    QString socketPath() const { return m_socketPath.isEmpty() ? defaultSocketPath() : m_socketPath; }

    QString m_socketPath;
};

}
