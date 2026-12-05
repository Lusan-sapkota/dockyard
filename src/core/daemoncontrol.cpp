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
    if (busy())
        return;
    setMessage({});
    m_process.start("pkexec", {"systemctl", "enable", "--now", "docker"});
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
                               : detail.isEmpty() ? QStringLiteral("Docker could not be enabled.") : detail);
}

void DaemonControl::setMessage(const QString &message)
{
    m_message = message;
    emit messageChanged();
}

}
