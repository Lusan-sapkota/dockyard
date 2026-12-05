#include "inspector.h"

#include <QClipboard>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QGuiApplication>
#include <QJsonDocument>
#include <QProcess>

#include "composeproject.h"
#include "details.h"
#include "terminal.h"

Inspector::Inspector(QObject *parent) : QObject(parent)
{
    connect(&m_client, &dockyard::DockerClient::inspected, this, &Inspector::setDetails);
    connect(&m_client, &dockyard::DockerClient::failed, this, &Inspector::setError);
    connect(&m_logFeed, &LogFeed::failed, this, &Inspector::setError);
    connect(&m_saver, &dockyard::ComposeFileSaver::done, this, &Inspector::setSaved);
    connect(&m_client, &dockyard::DockerClient::acted, this, [this](const QString &id, const QString &action) {
        m_acting = false;
        if (id == m_id && action == "remove")
            close();
    });
    connect(&m_saver, &dockyard::ComposeFileSaver::checked, this, &Inspector::setSaveMessage);
    m_reload.setSingleShot(true);
    m_reload.setInterval(300);
    connect(&m_reload, &QTimer::timeout, this, &Inspector::reload);
}

void Inspector::handleEvent(const QString &type, const QString &action, const QString &id, const QVariantMap &attributes, qint64 timeNano)
{
    if (m_id.isEmpty())
        return;
    const bool same = type == m_kind && (id == m_id || (type == "container" && id.startsWith(m_id)));
    if (same && (action == "destroy" || action == "delete"))
        return close();
    const bool inProject = m_kind == "compose" && type == "container"
        && attributes.value("com.docker.compose.project.working_dir").toString() == m_id;
    if ((same || inProject) && action == "start")
        m_logFeed.resume(timeNano);
    if (same && action == "start")
        m_statsFeed.start(m_id);
    if ((same || inProject) && !m_reload.isActive())
        m_reload.start();
}

void Inspector::reload()
{
    if (m_id.isEmpty())
        return;
    if (m_kind == "compose")
        m_client.composeContainers(m_id);
    else
        m_client.inspect(m_kind, m_id);
}

void Inspector::open(const QString &kind, const QString &id, const QString &title)
{
    m_kind = kind;
    m_id = id;
    m_title = title;
    m_facts.clear();
    m_raw.clear();
    m_saveMessage.clear();
    m_logFeed.clear();
    m_statsFeed.stop();
    if (kind == "container")
        m_statsFeed.start(id);
    refresh();
}

void Inspector::close()
{
    m_id.clear();
    m_logFeed.clear();
    m_statsFeed.stop();
    emit changed();
}

void Inspector::refresh()
{
    if (m_id.isEmpty())
        return;
    m_loading = true;
    m_error.clear();
    if (m_kind == "compose")
        return refreshCompose();
    m_client.inspect(m_kind, m_id);
    if (m_kind == "container")
        m_logFeed.load(m_kind, m_id);
    emit changed();
}

void Inspector::refreshCompose()
{
    m_client.composeContainers(m_id);
    QFile file(composeFilePath());
    m_raw = file.open(QIODevice::ReadOnly) ? QString::fromUtf8(file.readAll()) : QString();
    m_fileTime = QFileInfo(file).lastModified();
    m_logFeed.load(m_kind, m_id);
    emit changed();
}

QString Inspector::composeFilePath() const
{
    const QString name = dockyard::findComposeFile(m_id);
    return name.isEmpty() ? QString() : QDir(m_id).filePath(name);
}

void Inspector::saveComposeFile(const QString &text)
{
    m_draft = text;
    m_saveMessage = QStringLiteral("Checking with docker compose...");
    m_saveFailed = false;
    m_saver.save(composeFilePath(), text, m_fileTime);
    emit changed();
}

void Inspector::checkComposeFile(const QString &text)
{
    m_saveMessage = QStringLiteral("Checking with docker compose...");
    m_saveFailed = false;
    m_saver.check(composeFilePath(), text);
    emit changed();
}

void Inspector::setSaveMessage(bool ok, const QString &message)
{
    m_saveMessage = message;
    m_saveFailed = !ok;
    emit changed();
}

void Inspector::setSaved(bool ok, const QString &message)
{
    m_saveMessage = message;
    m_saveFailed = !ok;
    if (ok) {
        m_raw = m_draft;
        m_fileTime = QFileInfo(composeFilePath()).lastModified();
    }
    emit changed();
}

void Inspector::copyText(const QString &text) const
{
    QGuiApplication::clipboard()->setText(text);
}

void Inspector::setDetails(const QString &id, const QByteArray &json)
{
    if (id != m_id)
        return;
    m_facts.clear();
    const bool compose = m_kind == "compose";
    for (const dockyard::Fact &fact : compose ? dockyard::composeFacts(m_id, json) : dockyard::summarize(m_kind, json))
        m_facts.append(QVariantMap{{"label", fact.label}, {"value", fact.value}});
    if (compose)
        m_statsFeed.setContainers(dockyard::runningContainerIds(json));
    else
        m_raw = QString::fromUtf8(QJsonDocument::fromJson(json).toJson(QJsonDocument::Indented));
    m_loading = false;
    emit changed();
}

void Inspector::act(const QString &action)
{
    if (m_acting || m_kind != "container")
        return;
    m_acting = true;
    m_error.clear();
    m_client.act(m_id, action);
    emit changed();
}

void Inspector::openTerminal()
{
    if (m_kind != "container")
        return;
    QStringList command = dockyard::terminalCommand(dockyard::findTerminal(), dockyard::execShellCommand(m_id));
    if (command.isEmpty())
        return setError(QStringLiteral("No terminal was found. Set $TERMINAL or install konsole, gnome-terminal or xterm."));
    const QString program = command.takeFirst();
    if (!QProcess::startDetached(program, command))
        setError(QStringLiteral("Could not start %1.").arg(program));
}

void Inspector::setError(const QString &message)
{
    m_acting = false;
    m_error = message;
    m_loading = false;
    emit changed();
}
