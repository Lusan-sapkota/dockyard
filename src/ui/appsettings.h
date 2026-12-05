#pragma once

#include <QObject>
#include <QSettings>

class AppSettings : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString theme READ theme WRITE setTheme NOTIFY themeChanged)
    Q_PROPERTY(bool trayEnabled READ trayEnabled WRITE setTrayEnabled NOTIFY trayEnabledChanged)
    Q_PROPERTY(bool scanHome READ scanHome WRITE setScanHome NOTIFY scanHomeChanged)
    Q_PROPERTY(QString socketPath READ socketPath CONSTANT)
public:
    explicit AppSettings(QString filePath = defaultFilePath(), QObject *parent = nullptr);

    static QString defaultFilePath();
    QString theme() const { return m_theme; }
    bool trayEnabled() const { return m_trayEnabled; }
    bool scanHome() const { return m_scanHome; }
    QString socketPath() const;

    void setTheme(const QString &theme);
    void setTrayEnabled(bool enabled);
    void setScanHome(bool enabled);

signals:
    void themeChanged();
    void trayEnabledChanged();
    void scanHomeChanged();

private:
    void applyTheme() const;

    QSettings m_store;
    QString m_theme;
    bool m_trayEnabled;
    bool m_scanHome;
};
