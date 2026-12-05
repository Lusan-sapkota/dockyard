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
    explicit DockerClient(QString socketPath = defaultSocketPath(), QObject *parent = nullptr);

    static QString defaultSocketPath();
    void listContainers();
    void fetch(Resource kind);
    void inspect(const QString &kind, const QString &id);
    void logs(const QString &containerId, int tail);

signals:
    void containersReady(const QList<dockyard::Container> &containers);
    void rowsReady(dockyard::Resource kind, const QList<dockyard::Row> &rows);
    void inspected(const QString &id, const QByteArray &json);
    void logsReady(const QString &id, const QString &text);
    void failed(const QString &message);

private:
    void get(const QString &path, std::function<void(const HttpResponse &)> done);

    QString m_socketPath;
};

}
