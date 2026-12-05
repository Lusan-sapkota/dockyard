#pragma once

#include <QDateTime>
#include <QObject>
#include <QProcess>
#include <QTemporaryFile>
#include <memory>

namespace dockyard {

// Fast checks while typing, an empty result means nothing obvious is wrong.
QString quickComposeCheck(const QString &text);

// Saves a compose file only after docker compose accepts it and nobody changed it on disk meanwhile.
class ComposeFileSaver : public QObject
{
    Q_OBJECT
public:
    explicit ComposeFileSaver(QObject *parent = nullptr);

    bool busy() const { return m_process.state() != QProcess::NotRunning; }
    void save(const QString &path, const QString &text, const QDateTime &loadedAt);
    void check(const QString &path, const QString &text);

signals:
    void done(bool ok, const QString &message);
    void checked(bool ok, const QString &message);

private:
    bool startCheck(const QString &path, const QString &text);
    void finish(bool valid);

    QProcess m_process;
    std::unique_ptr<QTemporaryFile> m_draft;
    QString m_path;
    QString m_text;
    bool m_write = false;
};

}
