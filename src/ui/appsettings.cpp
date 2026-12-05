#include "appsettings.h"

#include <QGuiApplication>
#include <QStandardPaths>
#include <QStyleHints>

#include "dockerclient.h"

AppSettings::AppSettings(QString filePath, QObject *parent)
    : QObject(parent), m_store(filePath, QSettings::IniFormat)
{
    m_theme = m_store.value("theme", "system").toString();
    m_trayEnabled = m_store.value("trayEnabled", true).toBool();
    m_scanHome = m_store.value("scanHome", true).toBool();
    applyTheme();
}

QString AppSettings::defaultFilePath()
{
    return QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation) + "/settings.ini";
}

QString AppSettings::socketPath() const
{
    return dockyard::DockerClient::defaultSocketPath();
}

void AppSettings::setTheme(const QString &theme)
{
    if (theme == m_theme)
        return;
    m_theme = theme;
    m_store.setValue("theme", theme);
    applyTheme();
    emit themeChanged();
}

void AppSettings::setTrayEnabled(bool enabled)
{
    if (enabled == m_trayEnabled)
        return;
    m_trayEnabled = enabled;
    m_store.setValue("trayEnabled", enabled);
    emit trayEnabledChanged();
}

void AppSettings::setScanHome(bool enabled)
{
    if (enabled == m_scanHome)
        return;
    m_scanHome = enabled;
    m_store.setValue("scanHome", enabled);
    emit scanHomeChanged();
}

void AppSettings::applyTheme() const
{
    const Qt::ColorScheme scheme = m_theme == "dark" ? Qt::ColorScheme::Dark
                                 : m_theme == "light" ? Qt::ColorScheme::Light
                                                      : Qt::ColorScheme::Unknown;
    QGuiApplication::styleHints()->setColorScheme(scheme);
}
