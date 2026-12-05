#pragma once

#include <QDateTime>
#include <QObject>
#include <QSettings>
#include <QVariantList>

class AppSettings : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString theme READ theme WRITE setTheme NOTIFY themeChanged)
    Q_PROPERTY(QString startPage READ startPage WRITE setStartPage NOTIFY startPageChanged)
    Q_PROPERTY(bool trayEnabled READ trayEnabled WRITE setTrayEnabled NOTIFY trayEnabledChanged)
    Q_PROPERTY(bool closeToTray READ closeToTray WRITE setCloseToTray NOTIFY closeToTrayChanged)
    Q_PROPERTY(bool notifications READ notifications WRITE setNotifications NOTIFY notificationsChanged)
    Q_PROPERTY(bool sidebarCollapsed READ sidebarCollapsed WRITE setSidebarCollapsed NOTIFY sidebarCollapsedChanged)
    Q_PROPERTY(bool scanHome READ scanHome WRITE setScanHome NOTIFY scanHomeChanged)
    Q_PROPERTY(bool confirmCompose READ confirmCompose WRITE setConfirmCompose NOTIFY confirmComposeChanged)
    Q_PROPERTY(int logLines READ logLines WRITE setLogLines NOTIFY logLinesChanged)
    Q_PROPERTY(QString dockerContext READ dockerContext WRITE setDockerContext NOTIFY dockerContextChanged)
    Q_PROPERTY(QVariantList contextChoices READ contextChoices CONSTANT)
    Q_PROPERTY(QString socketPath READ socketPath NOTIFY dockerContextChanged)
    Q_PROPERTY(QString filePath READ filePath CONSTANT)
public:
    explicit AppSettings(QString filePath = defaultFilePath(), QObject *parent = nullptr);

    static QString defaultFilePath();
    QString theme() const { return m_theme; }
    QString startPage() const { return m_startPage; }
    bool trayEnabled() const { return m_trayEnabled; }
    bool closeToTray() const { return m_closeToTray; }
    bool notifications() const { return m_notifications; }
    bool sidebarCollapsed() const { return m_sidebarCollapsed; }
    QDateTime lastUpdateCheck() const { return m_store.value("lastUpdateCheck").toDateTime(); }
    void setLastUpdateCheck(const QDateTime &time) { m_store.setValue("lastUpdateCheck", time); }
    bool scanHome() const { return m_scanHome; }
    bool confirmCompose() const { return m_confirmCompose; }
    int logLines() const { return m_logLines; }
    QString dockerContext() const { return m_dockerContext; }
    QVariantList contextChoices() const;
    QString socketPath() const;
    QString filePath() const { return m_store.fileName(); }

    void setTheme(const QString &theme);
    void setStartPage(const QString &page) { store("startPage", m_startPage, page, &AppSettings::startPageChanged); }
    void setTrayEnabled(bool on) { store("trayEnabled", m_trayEnabled, on, &AppSettings::trayEnabledChanged); }
    void setCloseToTray(bool on) { store("closeToTray", m_closeToTray, on, &AppSettings::closeToTrayChanged); }
    void setNotifications(bool on) { store("notifications", m_notifications, on, &AppSettings::notificationsChanged); }
    void setSidebarCollapsed(bool on) { store("sidebarCollapsed", m_sidebarCollapsed, on, &AppSettings::sidebarCollapsedChanged); }
    void setScanHome(bool on) { store("scanHome", m_scanHome, on, &AppSettings::scanHomeChanged); }
    void setConfirmCompose(bool on) { store("confirmCompose", m_confirmCompose, on, &AppSettings::confirmComposeChanged); }
    void setLogLines(int lines) { store("logLines", m_logLines, lines, &AppSettings::logLinesChanged); }
    void setDockerContext(const QString &name);

signals:
    void themeChanged();
    void startPageChanged();
    void trayEnabledChanged();
    void closeToTrayChanged();
    void notificationsChanged();
    void sidebarCollapsedChanged();
    void scanHomeChanged();
    void confirmComposeChanged();
    void logLinesChanged();
    void dockerContextChanged();

private:
    template <typename T>
    void store(const char *key, T &member, const T &value, void (AppSettings::*changed)())
    {
        if (member == value)
            return;
        member = value;
        m_store.setValue(key, value);
        emit (this->*changed)();
    }
    void applyTheme() const;

    QSettings m_store;
    QString m_theme;
    QString m_startPage;
    bool m_trayEnabled;
    bool m_closeToTray;
    bool m_notifications;
    bool m_sidebarCollapsed;
    bool m_scanHome;
    bool m_confirmCompose;
    int m_logLines;
    QString m_dockerContext;
};
