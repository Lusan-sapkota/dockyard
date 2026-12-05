#pragma once

#include <QObject>
#include <QProcess>

namespace dockyard {

// Runs docker compose commands inside a project folder and streams the output.
class ComposeRunner : public QObject
{
    Q_OBJECT
public:
    explicit ComposeRunner(QObject *parent = nullptr);

    bool busy() const { return m_process.state() != QProcess::NotRunning; }
    void run(const QString &projectDir, const QStringList &args);
    void stop();

signals:
    void output(const QString &text);
    void finished(bool ok);

private:
    QProcess m_process;
};

}
