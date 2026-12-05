#pragma once

#include <QAbstractListModel>

#include "dockerclient.h"

class ResourceModel : public QAbstractListModel
{
    Q_OBJECT
    Q_PROPERTY(QString error READ error NOTIFY errorChanged)
public:
    enum Role { TitleRole = Qt::UserRole + 1, SubtitleRole, DetailRole, IdRole, ProjectRole };

    explicit ResourceModel(dockyard::Resource kind, QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    QString error() const { return m_error; }
    Q_INVOKABLE void refresh();

signals:
    void errorChanged();

private:
    void setRows(dockyard::Resource kind, const QList<dockyard::Row> &rows);
    void setError(const QString &message);

    dockyard::Resource m_kind;
    dockyard::DockerClient m_client;
    QList<dockyard::Row> m_rows;
    QString m_error;
};
