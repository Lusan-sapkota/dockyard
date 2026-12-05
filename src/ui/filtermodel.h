#pragma once

#include <QSortFilterProxyModel>
#include <QStringList>

// Filters any list model by a search text over its string roles and by an allowed set of states.
class FilterModel : public QSortFilterProxyModel
{
    Q_OBJECT
    Q_PROPERTY(QString text MEMBER m_text WRITE setText NOTIFY filterChanged)
    Q_PROPERTY(QStringList states MEMBER m_states WRITE setStates NOTIFY filterChanged)
    Q_PROPERTY(QString stateRole MEMBER m_stateRole WRITE setStateRole NOTIFY filterChanged)
public:
    using QSortFilterProxyModel::QSortFilterProxyModel;

    void setText(const QString &text);
    void setStates(const QStringList &states);
    void setStateRole(const QString &role);
    Q_INVOKABLE int sourceRow(int row) const;

signals:
    void filterChanged();

protected:
    bool filterAcceptsRow(int row, const QModelIndex &parent) const override;

private:
    int roleId(const QString &name) const;

    QString m_text;
    QStringList m_states;
    QString m_stateRole;
};
