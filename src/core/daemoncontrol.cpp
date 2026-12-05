#include "daemoncontrol.h"

namespace dockyard {

DaemonControl::DaemonControl(QObject *parent) : QObject(parent)
{
    connect(&m_process, &QProcess::finished, this, [this](int code) { onFinished(code); });
    connect(&m_process, &QProcess::errorOccurred, this, [this](QProcess::ProcessError error) {
        if (error == QProcess::FailedToStart) {
            setMessage(QStringLiteral("pkexec is not installed, so Docker cannot be enabled from here."));
            emit busyChanged();
        }
    });
}

void DaemonControl::enable()
{
    run({"enable", "--now", "docker"});
}

void DaemonControl::disable()
{
    // The socket unit must go too, or systemd restarts Docker on the next connection.
    run({"disable", "--now", "docker.service", "docker.socket"});
}

void DaemonControl::run(const QStringList &systemctlArgs)
{
    if (busy())
        return;
    setMessage({});
    m_process.start("pkexec", QStringList{"systemctl"} + systemctlArgs);
    emit busyChanged();
}

void DaemonControl::onFinished(int exitCode)
{
    emit busyChanged();
    if (exitCode == 0) {
        emit succeeded();
        return;
    }
    // pkexec exits with 126 when the authentication dialog is dismissed.
    const QString detail = QString::fromUtf8(m_process.readAllStandardError()).trimmed();
    setMessage(exitCode == 126 ? QStringLiteral("Authentication was cancelled.")
                               : detail.isEmpty() ? QStringLiteral("The Docker service could not be changed.") : detail);
}

void DaemonControl::setMessage(const QString &message)
{
    m_message = message;
    emit messageChanged();
}

}
