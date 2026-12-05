#pragma once

#include <QObject>
#include <QSet>
#include <QVariantMap>

// Picks the Docker events and compose results worth a desktop notification.
class Notifier : public QObject
{
    Q_OBJECT
public:
    using QObject::QObject;

    void handleEvent(const QString &type, const QString &action, const QString &id, const QVariantMap &attributes);
    void composeFinished(const QString &project, const QString &command, bool ok);

signals:
    void notify(const QString &title, const QString &message, bool warning);

private:
    QSet<QString> m_killed;
};
