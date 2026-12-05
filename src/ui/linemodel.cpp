#include "linemodel.h"

#include "logfeed.h"

QVariant LineModel::data(const QModelIndex &index, int role) const
{
    if (role != Qt::UserRole || !index.isValid() || index.row() >= m_rows.size())
        return {};
    return m_rows.at(index.row());
}

void LineModel::setFilter(const QString &text)
{
    if (m_filter == text)
        return;
    m_filter = text;
    // Smart case like rg, and plain text when the regex is invalid.
    const auto options = text == text.toLower() ? QRegularExpression::CaseInsensitiveOption : QRegularExpression::NoPatternOption;
    m_regex = QRegularExpression(text, options);
    if (!m_regex.isValid())
        m_regex = QRegularExpression(QRegularExpression::escape(text), options);
    rebuild();
    emit filterChanged();
}

QObject *LineModel::feed() const
{
    return m_feed;
}

void LineModel::setFeed(QObject *feed)
{
    if (m_feed)
        disconnect(m_feed, nullptr, this, nullptr);
    m_feed = qobject_cast<LogFeed *>(feed);
    if (m_feed) {
        connect(m_feed, &LogFeed::reset, this, [this] { setLines(m_feed->lines()); });
        connect(m_feed, &LogFeed::appended, this, &LineModel::append);
        setLines(m_feed->lines());
    }
    emit feedChanged();
}

void LineModel::setLines(const QStringList &lines)
{
    m_all = lines;
    rebuild();
    emit totalChanged();
    emit replaced();
}

void LineModel::append(QStringList lines, int dropped)
{
    qsizetype removed = 0;
    for (qsizetype i = 0; i < dropped && i < m_all.size(); ++i)
        removed += matches(m_all.at(i));
    m_all.remove(0, qMin<qsizetype>(dropped, m_all.size()));
    m_all += lines;
    // A view handles one reset faster than thousands of single row changes.
    if (lines.size() + removed > 1000) {
        rebuild();
        emit totalChanged();
        return;
    }
    if (removed > 0) {
        beginRemoveRows({}, 0, int(removed) - 1);
        m_rows.remove(0, removed);
        endRemoveRows();
    }
    lines.removeIf([this](const QString &line) { return !matches(line); });
    if (!lines.isEmpty()) {
        beginInsertRows({}, int(m_rows.size()), int(m_rows.size() + lines.size()) - 1);
        m_rows += lines;
        endInsertRows();
    }
    emit totalChanged();
}

void LineModel::rebuild()
{
    beginResetModel();
    m_rows = m_all;
    if (!m_filter.isEmpty())
        m_rows.removeIf([this](const QString &line) { return !matches(line); });
    endResetModel();
}
