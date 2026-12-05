#include "containermodel.h"

#include <algorithm>

ContainerModel::ContainerModel(QObject *parent) : QAbstractListModel(parent)
{
    connect(&m_client, &dockyard::DockerClient::containersReady, this, &ContainerModel::setContainers);
    connect(&m_client, &dockyard::DockerClient::failed, this, &ContainerModel::setError);
}

int ContainerModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_containers.size();
}

QVariant ContainerModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() >= m_containers.size())
        return {};
    const dockyard::Container &c = m_containers.at(index.row());
    switch (role) {
    case NameRole: return c.name;
    case ImageRole: return c.image;
    case StateRole: return c.state;
    case StatusRole: return c.status;
    case IdRole: return c.id;
    }
    return {};
}

QHash<int, QByteArray> ContainerModel::roleNames() const
{
    return {{NameRole, "name"}, {ImageRole, "image"}, {StateRole, "containerState"}, {StatusRole, "status"}, {IdRole, "itemId"}};
}

void ContainerModel::refresh()
{
    m_client.listContainers();
}

void ContainerModel::setContainers(const QList<dockyard::Container> &containers)
{
    // A full reset scrolls views to the top, so same rows in the same order only update in place.
    if (!containers.isEmpty() && std::ranges::equal(m_containers, containers, {}, &dockyard::Container::id, &dockyard::Container::id)) {
        m_containers = containers;
        emit dataChanged(index(0), index(rowCount() - 1));
    } else {
        beginResetModel();
        m_containers = containers;
        endResetModel();
    }
    setError({});
}

void ContainerModel::setError(const QString &message)
{
    if (!message.isEmpty()) {
        beginResetModel();
        m_containers.clear();
        endResetModel();
    }
    if (m_error != message) {
        m_error = message;
        emit errorChanged();
    }
}
