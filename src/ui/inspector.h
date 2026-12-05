#pragma once

#include <QObject>
#include <QTimer>
#include <QVariantList>

#include "composefile.h"
#include "composerunner.h"
#include "dockerclient.h"

class Inspector : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool active READ active NOTIFY changed)
    Q_PROPERTY(bool loading READ loading NOTIFY changed)
    Q_PROPERTY(QString kind READ kind NOTIFY changed)
    Q_PROPERTY(QString title READ title NOTIFY changed)
    Q_PROPERTY(QString itemId READ itemId NOTIFY changed)
    Q_PROPERTY(QVariantList facts READ facts NOTIFY changed)
    Q_PROPERTY(QString raw READ raw NOTIFY changed)
    Q_PROPERTY(QStringList rawLines READ rawLines NOTIFY changed)
    Q_PROPERTY(QStringList logLines READ logLines NOTIFY changed)
    Q_PROPERTY(QString error READ error NOTIFY changed)
    Q_PROPERTY(bool acting READ acting NOTIFY changed)
    Q_PROPERTY(bool saving READ saving NOTIFY changed)
    Q_PROPERTY(QString saveMessage READ saveMessage NOTIFY changed)
    Q_PROPERTY(bool saveFailed READ saveFailed NOTIFY changed)
public:
    explicit Inspector(QObject *parent = nullptr);

    bool active() const { return !m_id.isEmpty(); }
    bool loading() const { return m_loading; }
    QString kind() const { return m_kind; }
    QString title() const { return m_title; }
    QString itemId() const { return m_id; }
    QVariantList facts() const { return m_facts; }
    QString raw() const { return m_raw; }
    QStringList rawLines() const { return m_raw.split('\n'); }
    QStringList logLines() const { return m_logLines; }
    QString error() const { return m_error; }
    bool acting() const { return m_acting; }
    bool saving() const { return m_saver.busy(); }
    QString saveMessage() const { return m_saveMessage; }
    bool saveFailed() const { return m_saveFailed; }

    Q_INVOKABLE void open(const QString &kind, const QString &id, const QString &title);
    Q_INVOKABLE void close();
    Q_INVOKABLE void refresh();
    Q_INVOKABLE void copyText(const QString &text) const;
    Q_INVOKABLE void act(const QString &action);
    Q_INVOKABLE void saveComposeFile(const QString &text);
    Q_INVOKABLE void checkComposeFile(const QString &text);
    Q_INVOKABLE QString quickCheck(const QString &text) const { return dockyard::quickComposeCheck(text); }
    void setLogTail(int lines) { m_logTail = lines; }
    void handleEvent(const QString &type, const QString &action, const QString &id, const QVariantMap &attributes);

signals:
    void changed();

private:
    void setDetails(const QString &id, const QByteArray &json);
    void setLogs(const QString &id, const QString &text);
    void setError(const QString &message);
    void refreshCompose();
    void reload();
    void setSaved(bool ok, const QString &message);
    void setSaveMessage(bool ok, const QString &message);
    QString composeFilePath() const;

    dockyard::DockerClient m_client;
    dockyard::ComposeRunner m_composeLogs;
    QTimer m_reload;
    QString m_composeLogsFor;
    QString m_composeBuffer;
    dockyard::ComposeFileSaver m_saver;
    QDateTime m_fileTime;
    QString m_draft;
    QString m_saveMessage;
    bool m_saveFailed = false;
    bool m_acting = false;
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
