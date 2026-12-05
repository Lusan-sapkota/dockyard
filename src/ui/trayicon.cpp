#include "trayicon.h"

#include <QApplication>

TrayIcon::TrayIcon(const QIcon &icon, const QString &tooltip, QObject *parent)
    : QObject(parent), m_tray(icon)
{
    m_tray.setToolTip(tooltip);
    m_menu.addAction(QStringLiteral("Show Dockyard"), this, &TrayIcon::showRequested);
    m_menu.addSeparator();
    m_menu.addAction(QStringLiteral("Quit"), qApp, &QApplication::quit);
    m_tray.setContextMenu(&m_menu);
    connect(&m_tray, &QSystemTrayIcon::activated, this, [this](QSystemTrayIcon::ActivationReason reason) {
        if (reason == QSystemTrayIcon::Trigger)
            emit showRequested();
    });
}
