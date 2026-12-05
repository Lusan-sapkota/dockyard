#pragma once

#include <QAbstractListModel>

#include "dockerclient.h"

class ContainerModel : public QAbstractListModel
{
    Q_OBJECT
    Q_PROPERTY(QString error READ error NOTIFY errorChanged)
public:
    enum Role { NameRole = Qt::UserRole + 1, ImageRole, StateRole, StatusRole, IdRole };

    explicit ContainerModel(QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    QString error() const { return m_error; }
    Q_INVOKABLE void refresh();

signals:
    void errorChanged();

private:
    void setContainers(const QList<dockyard::Container> &containers);
    void setError(const QString &message);

    dockyard::DockerClient m_client;
    QList<dockyard::Container> m_containers;
    QString m_error;
};
