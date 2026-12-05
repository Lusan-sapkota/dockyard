#include "filtermodel.h"

void FilterModel::setText(const QString &text)
{
    m_text = text.trimmed();
    invalidateFilter();
    emit filterChanged();
}

void FilterModel::setStates(const QStringList &states)
{
    m_states = states;
    invalidateFilter();
    emit filterChanged();
}

void FilterModel::setStateRole(const QString &role)
{
    m_stateRole = role;
    invalidateFilter();
    emit filterChanged();
}

int FilterModel::sourceRow(int row) const
{
    return mapToSource(index(row, 0)).row();
}

int FilterModel::roleId(const QString &name) const
{
    return sourceModel()->roleNames().key(name.toUtf8(), -1);
}

bool FilterModel::filterAcceptsRow(int row, const QModelIndex &parent) const
{
    const QModelIndex item = sourceModel()->index(row, 0, parent);
    if (!m_states.isEmpty() && !m_states.contains(item.data(roleId(m_stateRole)).toString()))
        return false;
    if (m_text.isEmpty())
        return true;
    for (const int role : sourceModel()->roleNames().keys()) {
        const QVariant value = item.data(role);
        if (value.typeId() == QMetaType::QString && value.toString().contains(m_text, Qt::CaseInsensitive))
            return true;
    }
    return false;
}
