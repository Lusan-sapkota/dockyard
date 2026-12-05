#pragma once

#include <QObject>

#include "container.h"

namespace dockyard {

class DockerClient : public QObject
{
    Q_OBJECT
public:
    explicit DockerClient(QString socketPath = defaultSocketPath(), QObject *parent = nullptr);

    static QString defaultSocketPath();
    void listContainers();

signals:
    void containersReady(const QList<dockyard::Container> &containers);
    void failed(const QString &message);

private:
    QString m_socketPath;
};

}
