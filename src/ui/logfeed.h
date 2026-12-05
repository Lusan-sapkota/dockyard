#pragma once

#include <QObject>
#include <QStringList>
#include <QTimer>

#include "composerunner.h"
#include "dockerclient.h"
#include "httpstream.h"
#include "logdemuxer.h"

// Loads or follows the logs of one container or compose project and hands out new lines as they arrive.
class LogFeed : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QStringList lines READ lines NOTIFY reset)
    Q_PROPERTY(bool following READ following WRITE setFollowing NOTIFY stateChanged)
    Q_PROPERTY(int since READ since WRITE setSince NOTIFY stateChanged)
public:
    explicit LogFeed(QString socketPath = {}, QObject *parent = nullptr);
    ~LogFeed() override { stop(); }

    QStringList lines() const { return m_lines; }
    bool following() const { return m_following; }
    int since() const { return m_since; }
    void setFollowing(bool on);
    // Seconds back from now, 0 for all.
    void setSince(int seconds);
    void setTail(int lines) { m_tail = lines; }

    // kind is container or compose, id is the container id or the project folder.
    void load(const QString &kind, const QString &id);
    // Follows again from the moment the container started, given in nanoseconds.
    void resume(qint64 startedNanos);
    void clear();

signals:
    void reset();
    void appended(const QStringList &lines, int dropped);
    void stateChanged();
    void failed(const QString &message);

private:
    // tail below zero means all lines, startedNanos above zero overrides since.
    void start(int tail, qint64 startedNanos = 0);
    void stop();
    void append(const QStringList &lines);
    void flush();
    void skipAhead();
    void appendCompose(const QString &text);
    void finish();

    dockyard::HttpStream m_http;
    dockyard::ComposeRunner m_compose;
    dockyard::LogDemuxer m_demux;
    QString m_partial;
    QString m_kind;
    QString m_id;
    QStringList m_lines;
    QStringList m_pending;
    QTimer m_batch;
    qsizetype m_chars = 0;
    bool m_following = false;
    bool m_stopping = false;
    bool m_skipping = false;
    int m_since = 0;
    int m_tail = 1000;
};
