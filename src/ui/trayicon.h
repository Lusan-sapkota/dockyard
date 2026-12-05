#pragma once

#include <QMenu>
#include <QSystemTrayIcon>

// A QMenu on QSystemTrayIcon is exported over DBusMenu, so Plasma draws it and Wayland needs no popup.
class TrayIcon : public QObject
{
    Q_OBJECT
public:
    explicit TrayIcon(const QIcon &icon, const QString &tooltip, QObject *parent = nullptr);

    void setVisible(bool visible) { m_tray.setVisible(visible); }
    void showMessage(const QString &title, const QString &message, bool warning)
    {
        m_tray.showMessage(title, message, warning ? QSystemTrayIcon::Warning : QSystemTrayIcon::Information);
    }

signals:
    void showRequested();

private:
    QSystemTrayIcon m_tray;
    QMenu m_menu;
};
