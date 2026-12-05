#pragma once

#include <QAbstractListModel>
#include <QPointer>
#include <QRegularExpression>
#include <QStringList>

class LogFeed;

// Lines for LineView, filtered in C++ so long or fast logs never become JavaScript objects.
class LineModel : public QAbstractListModel
{
    Q_OBJECT
    Q_PROPERTY(QString filter READ filter WRITE setFilter NOTIFY filterChanged)
    Q_PROPERTY(int total READ total NOTIFY totalChanged)
    Q_PROPERTY(QObject *feed READ feed WRITE setFeed NOTIFY feedChanged)
public:
    using QAbstractListModel::QAbstractListModel;

    int rowCount(const QModelIndex &parent = {}) const override { return parent.isValid() ? 0 : int(m_rows.size()); }
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override { return {{Qt::UserRole, "line"}}; }

    QString filter() const { return m_filter; }
    void setFilter(const QString &text);
    int total() const { return int(m_all.size()); }
    QObject *feed() const;
    // Follows a LogFeed directly, so appended lines skip QML.
    void setFeed(QObject *feed);

    Q_INVOKABLE void setLines(const QStringList &lines);
    void append(QStringList lines, int dropped);
    Q_INVOKABLE QString joined() const { return m_rows.join('\n'); }

signals:
    void filterChanged();
    void totalChanged();
    void feedChanged();
    void replaced();

private:
    bool matches(const QString &line) const { return m_filter.isEmpty() || m_regex.match(line).hasMatch(); }
    void rebuild();

    QPointer<LogFeed> m_feed;
    QString m_filter;
    QRegularExpression m_regex;
    QStringList m_all;
    QStringList m_rows;
};
