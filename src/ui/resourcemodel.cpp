#include "resourcemodel.h"

#include <algorithm>

ResourceModel::ResourceModel(dockyard::Resource kind, QObject *parent) : QAbstractListModel(parent), m_kind(kind)
{
    connect(&m_client, &dockyard::DockerClient::rowsReady, this, &ResourceModel::setRows);
    connect(&m_client, &dockyard::DockerClient::failed, this, &ResourceModel::setError);
}

int ResourceModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_rows.size();
}

QVariant ResourceModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() >= m_rows.size())
        return {};
    const dockyard::Row &row = m_rows.at(index.row());
    switch (role) {
    case TitleRole: return row.title;
    case SubtitleRole: return row.subtitle;
    case DetailRole: return row.detail;
    case IdRole: return row.id;
    case ProjectRole: return row.project;
    }
    return {};
}

QHash<int, QByteArray> ResourceModel::roleNames() const
{
    return {{TitleRole, "title"}, {SubtitleRole, "subtitle"}, {DetailRole, "detail"}, {IdRole, "itemId"}, {ProjectRole, "composeProject"}};
}

void ResourceModel::refresh()
{
    m_client.fetch(m_kind);
}

void ResourceModel::setRows(dockyard::Resource, const QList<dockyard::Row> &rows)
{
    if (!rows.isEmpty() && std::ranges::equal(m_rows, rows, {}, &dockyard::Row::id, &dockyard::Row::id)) {
        m_rows = rows;
        emit dataChanged(index(0), index(rowCount() - 1));
    } else {
        beginResetModel();
        m_rows = rows;
        endResetModel();
    }
    setError({});
}

void ResourceModel::setError(const QString &message)
{
    if (!message.isEmpty()) {
        beginResetModel();
        m_rows.clear();
        endResetModel();
    }
    if (m_error != message) {
        m_error = message;
        emit errorChanged();
    }
}
