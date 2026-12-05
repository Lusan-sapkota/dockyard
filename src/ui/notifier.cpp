#include "notifier.h"

void Notifier::handleEvent(const QString &type, const QString &action, const QString &id, const QVariantMap &attributes)
{
    if (type != "container")
        return;
    // Stop, kill and restart send a kill event first, so only exits nobody asked for are reported.
    if (action == "kill") {
        m_killed.insert(id);
        return;
    }
    if (action != "die" || m_killed.remove(id))
        return;
    const QString code = attributes.value("exitCode").toString();
    if (!code.isEmpty() && code != "0")
        emit notify(QStringLiteral("%1 stopped").arg(attributes.value("name").toString()),
                    QStringLiteral("The container exited with code %1.").arg(code), true);
}

void Notifier::composeFinished(const QString &project, const QString &command, bool ok)
{
    emit notify(QStringLiteral("docker compose %1 %2").arg(command, ok ? "finished" : "failed"),
                QStringLiteral("Project %1").arg(project), !ok);
}
