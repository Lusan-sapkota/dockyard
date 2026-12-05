#include "appsettings.h"

#include <QGuiApplication>
#include <QStandardPaths>
#include <QStyleHints>

#include "dockerclient.h"
#include "dockercontext.h"

AppSettings::AppSettings(QString filePath, QObject *parent)
    : QObject(parent), m_store(filePath, QSettings::IniFormat)
{
    m_theme = m_store.value("theme", "system").toString();
    m_startPage = m_store.value("startPage", "Containers").toString();
    m_trayEnabled = m_store.value("trayEnabled", true).toBool();
    m_closeToTray = m_store.value("closeToTray", false).toBool();
    m_notifications = m_store.value("notifications", true).toBool();
    m_sidebarCollapsed = m_store.value("sidebarCollapsed", false).toBool();
    m_scanHome = m_store.value("scanHome", true).toBool();
    m_confirmCompose = m_store.value("confirmCompose", true).toBool();
    m_logLines = m_store.value("logLines", 1000).toInt();
    // Until the user picks one, Dockyard uses the same context as the docker command.
    m_dockerContext = m_store.value("dockerContext", dockyard::currentContext()).toString();
    dockyard::useContext(m_dockerContext);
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

QVariantList AppSettings::contextChoices() const
{
    QVariantList choices;
    for (const dockyard::DockerContext &context : dockyard::listContexts())
        choices.append(QVariantMap{{"label", context.name}, {"value", context.name}});
    return choices;
}

void AppSettings::setDockerContext(const QString &name)
{
    if (name == m_dockerContext)
        return;
    dockyard::useContext(name);
    store("dockerContext", m_dockerContext, name, &AppSettings::dockerContextChanged);
}

void AppSettings::setTheme(const QString &theme)
{
    store("theme", m_theme, theme, &AppSettings::themeChanged);
    applyTheme();
}

void AppSettings::applyTheme() const
{
    const Qt::ColorScheme scheme = m_theme == "dark" ? Qt::ColorScheme::Dark
                                 : m_theme == "light" ? Qt::ColorScheme::Light
                                                      : Qt::ColorScheme::Unknown;
    QGuiApplication::styleHints()->setColorScheme(scheme);
}
