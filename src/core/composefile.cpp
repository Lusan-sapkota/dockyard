#include "composefile.h"

#include <QDir>
#include <QFileInfo>
#include <QRegularExpression>
#include <QSaveFile>

namespace dockyard {

QString quickComposeCheck(const QString &text)
{
    if (text.trimmed().isEmpty())
        return QStringLiteral("The file is empty.");
    const QStringList lines = text.split('\n');
    bool topLevel = false;
    for (qsizetype i = 0; i < lines.size(); ++i) {
        const QString &line = lines[i];
        const qsizetype indent = line.size() - QString(line).remove(QRegularExpression("^[ \t]+")).size();
        if (line.left(indent).contains('\t'))
            return QString("Line %1 is indented with a tab, YAML needs spaces.").arg(i + 1);
        topLevel = topLevel || line.startsWith("services:") || line.startsWith("include:");
    }
    return topLevel ? QString() : QStringLiteral("The file needs a top level services key.");
}

ComposeFileSaver::ComposeFileSaver(QObject *parent) : QObject(parent)
{
    connect(&m_process, &QProcess::finished, this, [this](int code, QProcess::ExitStatus status) {
        finish(code == 0 && status == QProcess::NormalExit);
    });
    connect(&m_process, &QProcess::errorOccurred, this, [this](QProcess::ProcessError error) {
        if (error == QProcess::FailedToStart)
            emit done(false, QStringLiteral("Could not run docker to check the file."));
    });
}

void ComposeFileSaver::save(const QString &path, const QString &text, const QDateTime &loadedAt)
{
    if (busy())
        return;
    const QFileInfo info(path);
    if (path.isEmpty() || !info.isFile())
        return emit done(false, QStringLiteral("This project has no compose file to save."));
    if (info.lastModified() != loadedAt)
        return emit done(false, QStringLiteral("The file changed on disk. Revert to load the new version first."));
    m_write = true;
    if (!startCheck(path, text))
        emit done(false, QStringLiteral("Could not write a draft next to the compose file."));
}

void ComposeFileSaver::check(const QString &path, const QString &text)
{
    if (busy())
        return;
    m_write = false;
    if (path.isEmpty() || !startCheck(path, text))
        emit checked(false, QStringLiteral("Could not write a draft next to the compose file."));
}

bool ComposeFileSaver::startCheck(const QString &path, const QString &text)
{
    const QFileInfo info(path);
    m_draft = std::make_unique<QTemporaryFile>(info.dir().filePath(".dockyard-XXXXXX." + info.suffix()));
    if (!m_draft->open() || m_draft->write(text.toUtf8()) < 0 || !m_draft->flush())
        return false;
    m_path = path;
    m_text = text;
    m_process.setWorkingDirectory(info.absolutePath());
    m_process.start("docker", {"compose", "-f", m_draft->fileName(), "config", "--quiet"});
    return true;
}

void ComposeFileSaver::finish(bool valid)
{
    // Errors name the draft, so point them at the real file instead.
    const QString errors = QString::fromUtf8(m_process.readAllStandardError()).trimmed()
                               .replace(m_draft->fileName(), QFileInfo(m_path).fileName());
    m_draft.reset();
    const QString rejected = errors.isEmpty() ? QStringLiteral("docker compose rejected the file.") : errors;
    if (!m_write)
        return emit checked(valid, valid ? QStringLiteral("Looks good, docker compose accepts this file.") : rejected);
    if (!valid)
        return emit done(false, rejected);
    QSaveFile file(m_path);
    const bool written = file.open(QIODevice::WriteOnly) && file.write(m_text.toUtf8()) >= 0 && file.commit();
    emit done(written, written ? QStringLiteral("Saved") : QStringLiteral("Could not write the compose file."));
}

}
