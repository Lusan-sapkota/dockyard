#include "composerunner.h"

namespace dockyard {

ComposeRunner::ComposeRunner(QObject *parent) : QObject(parent)
{
    m_process.setProcessChannelMode(QProcess::MergedChannels);
    connect(&m_process, &QProcess::readyRead, this, [this] { emit output(QString::fromUtf8(m_process.readAll())); });
    connect(&m_process, &QProcess::finished, this, [this](int code, QProcess::ExitStatus status) {
        emit finished(code == 0 && status == QProcess::NormalExit);
    });
    connect(&m_process, &QProcess::errorOccurred, this, [this](QProcess::ProcessError error) {
        if (error == QProcess::FailedToStart) {
            emit output(QStringLiteral("Could not run docker. Is it installed?\n"));
            emit finished(false);
        }
    });
}

void ComposeRunner::run(const QString &projectDir, const QStringList &args)
{
    if (busy())
        return;
    m_process.setWorkingDirectory(projectDir);
    m_process.start("docker", QStringList{"compose"} + args);
}

void ComposeRunner::stop()
{
    if (!busy())
        return;
    m_process.kill();
    m_process.waitForFinished(1000);
}

}
