#pragma once

#include <QObject>
#include <QProcess>

namespace dockyard {

// Starts and enables the Docker service through polkit, so the password is never handled here.
class DaemonControl : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(QString message READ message NOTIFY messageChanged)
public:
    explicit DaemonControl(QObject *parent = nullptr);

    bool busy() const { return m_process.state() != QProcess::NotRunning; }
    QString message() const { return m_message; }
    Q_INVOKABLE void enable();

signals:
    void busyChanged();
    void messageChanged();
    void succeeded();

private:
    void onFinished(int exitCode);
    void setMessage(const QString &message);

    QProcess m_process;
    QString m_message;
};

}
