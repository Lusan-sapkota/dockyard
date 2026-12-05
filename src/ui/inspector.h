#pragma once

#include <QObject>
#include <QVariantList>

#include "dockerclient.h"

class Inspector : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool active READ active NOTIFY changed)
    Q_PROPERTY(bool loading READ loading NOTIFY changed)
    Q_PROPERTY(QString kind READ kind NOTIFY changed)
    Q_PROPERTY(QString title READ title NOTIFY changed)
    Q_PROPERTY(QVariantList facts READ facts NOTIFY changed)
    Q_PROPERTY(QStringList rawLines READ rawLines NOTIFY changed)
    Q_PROPERTY(QStringList logLines READ logLines NOTIFY changed)
    Q_PROPERTY(QString error READ error NOTIFY changed)
public:
    explicit Inspector(QObject *parent = nullptr);

    bool active() const { return !m_id.isEmpty(); }
    bool loading() const { return m_loading; }
    QString kind() const { return m_kind; }
    QString title() const { return m_title; }
    QVariantList facts() const { return m_facts; }
    QStringList rawLines() const { return m_raw.split('\n'); }
    QStringList logLines() const { return m_logLines; }
    QString error() const { return m_error; }

    Q_INVOKABLE void open(const QString &kind, const QString &id, const QString &title);
    Q_INVOKABLE void close();
    Q_INVOKABLE void refresh();
    Q_INVOKABLE void copyText(const QString &text) const;
    void setLogTail(int lines) { m_logTail = lines; }

signals:
    void changed();

private:
    void setDetails(const QString &id, const QByteArray &json);
    void setLogs(const QString &id, const QString &text);
    void setError(const QString &message);

    dockyard::DockerClient m_client;
    QString m_kind;
    QString m_id;
    QString m_title;
    QVariantList m_facts;
    QString m_raw;
    QString m_logs;
    QStringList m_logLines;
    QString m_error;
    bool m_loading = false;
    int m_logTail = 1000;
};
