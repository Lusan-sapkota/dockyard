#include "updater.h"

#include <QCoreApplication>
#include <QDesktopServices>
#include <QDir>
#include <QJsonDocument>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QStandardPaths>

#include <filesystem>

#include "appinfo.h"
#include "appsettings.h"

Updater::Updater(AppSettings &settings, QObject *parent)
    : QObject(parent), m_settings(settings), m_kind(dockyard::installKind())
{
    connect(&m_daily, &QTimer::timeout, this, &Updater::checkIfDue);
    m_daily.start(std::chrono::hours(1));
    QTimer::singleShot(std::chrono::seconds(30), this, &Updater::checkIfDue);
    connect(&m_process, &QProcess::finished, this, &Updater::onInstalled);
    connect(&m_process, &QProcess::errorOccurred, this, [this](QProcess::ProcessError error) {
        if (error == QProcess::FailedToStart)
            setState("failed", "pkexec is not installed, so the update cannot be installed from here.");
    });
}

void Updater::checkIfDue()
{
    const QDateTime last = m_settings.lastUpdateCheck();
    if (m_state == "idle" && (!last.isValid() || last.secsTo(QDateTime::currentDateTime()) > 24 * 3600))
        fetchRelease(true);
}

QNetworkReply *Updater::get(const QUrl &url)
{
    if (!m_network)
        m_network = new QNetworkAccessManager(this);
    QNetworkRequest request(url);
    request.setHeader(QNetworkRequest::UserAgentHeader, "Dockyard");
    request.setRawHeader("Accept", "application/vnd.github+json");
    request.setTransferTimeout(std::chrono::seconds(30));
    return m_network->get(request);
}

void Updater::fetchRelease(bool quiet)
{
    if (m_state == "checking" || m_state == "downloading" || m_state == "installing")
        return;
    if (!quiet)
        setState("checking");
    QNetworkReply *reply = get(QUrl("https://api.github.com/repos/" + dockyard::appRepository() + "/releases/latest"));
    connect(reply, &QNetworkReply::finished, this, [this, reply, quiet] { onRelease(reply, quiet); });
}

void Updater::onRelease(QNetworkReply *reply, bool quiet)
{
    reply->deleteLater();
    const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
    if (reply->error() != QNetworkReply::NoError && status != 404) {
        quiet ? setState("idle") : setState("failed", "Could not reach GitHub: " + reply->errorString());
        return;
    }
    m_settings.setLastUpdateCheck(QDateTime::currentDateTime());
    m_release = status == 404 ? dockyard::Release{} : dockyard::parseRelease(QJsonDocument::fromJson(reply->readAll()).object());
    if (!dockyard::isNewer(m_release.version, QCoreApplication::applicationVersion())) {
        quiet ? setState("idle") : setState("current", "Dockyard is up to date.");
        return;
    }
    m_asset = dockyard::assetFor(m_kind, m_release.assets.keys());
    setState("available", m_asset.isEmpty() ? "Download it from the release page." : QString());
    if (quiet)
        emit available(m_release.version);
}

void Updater::install()
{
    if (m_state != "available" || m_asset.isEmpty())
        return;
    setState("downloading", "Checking the signature...");
    QNetworkReply *reply = get(m_release.assets.value("SHA256SUMS"));
    connect(reply, &QNetworkReply::finished, this, [this, reply] {
        reply->deleteLater();
        m_sums = reply->readAll();
        reply->error() == QNetworkReply::NoError ? fetchSignature() : setState("failed", "The checksums could not be downloaded.");
    });
}

void Updater::fetchSignature()
{
    QNetworkReply *reply = get(m_release.assets.value("SHA256SUMS.sig"));
    connect(reply, &QNetworkReply::finished, this, [this, reply] {
        reply->deleteLater();
        QFile key(":/release-key.pem");
        const bool signedByUs = reply->error() == QNetworkReply::NoError && key.open(QIODevice::ReadOnly)
                                && dockyard::verifySignature(m_sums, reply->readAll(), key.readAll());
        m_expected = dockyard::checksumFor(m_sums, m_asset);
        if (!signedByUs || m_expected.isEmpty())
            return setState("failed", "This release is not signed by the Dockyard key, so it was not installed.");
        download();
    });
}

QString Updater::downloadPath() const
{
    if (m_kind == dockyard::InstallKind::AppImage)
        return qEnvironmentVariable("APPIMAGE") + ".download";
    const QString dir = QStandardPaths::writableLocation(QStandardPaths::CacheLocation);
    QDir().mkpath(dir);
    return dir + "/" + m_asset;
}

void Updater::download()
{
    m_file.setFileName(downloadPath());
    if (!m_file.open(QIODevice::WriteOnly | QIODevice::Truncate))
        return setState("failed", "Could not write " + m_file.fileName() + ": " + m_file.errorString());
    m_hash.reset();
    setState("downloading");
    QNetworkReply *reply = get(m_release.assets.value(m_asset));
    // Writes as it arrives, so a large package never sits in memory.
    connect(reply, &QNetworkReply::readyRead, this, [this, reply] {
        const QByteArray chunk = reply->readAll();
        m_hash.addData(chunk);
        m_file.write(chunk);
    });
    connect(reply, &QNetworkReply::downloadProgress, this, [this](qint64 received, qint64 total) {
        m_progress = total > 0 ? int(received * 100 / total) : 0;
        emit changed();
    });
    connect(reply, &QNetworkReply::finished, this, [this, reply] { finishDownload(reply); });
}

void Updater::finishDownload(QNetworkReply *reply)
{
    reply->deleteLater();
    m_file.close();
    if (reply->error() != QNetworkReply::NoError || m_hash.result().toHex() != m_expected) {
        m_file.remove();
        return setState("failed", reply->error() != QNetworkReply::NoError ? "The download failed: " + reply->errorString()
                                                                           : "The download does not match its signed checksum.");
    }
    apply();
}

void Updater::apply()
{
    const QString path = m_file.fileName();
    if (m_kind == dockyard::InstallKind::AppImage) {
        m_file.setPermissions(m_file.permissions() | QFile::ExeOwner | QFile::ExeGroup | QFile::ExeOther);
        std::error_code error;
        std::filesystem::rename(path.toStdString(), qEnvironmentVariable("APPIMAGE").toStdString(), error);
        return error ? setState("failed", QString::fromStdString(error.message())) : setState("ready");
    }
    setState("installing", "Waiting for your password...");
    if (m_kind == dockyard::InstallKind::Deb)
        m_process.start("pkexec", {"apt-get", "install", "-y", path});
    else if (!QStandardPaths::findExecutable("dnf").isEmpty())
        m_process.start("pkexec", {"dnf", "install", "-y", path});
    else
        m_process.start("pkexec", {"zypper", "--non-interactive", "install", "--allow-unsigned-rpm", path});
}

void Updater::onInstalled(int exitCode)
{
    if (exitCode == 0) {
        QFile::remove(m_file.fileName());
        return setState("ready");
    }
    // pkexec exits with 126 when the password prompt is dismissed.
    const QString detail = QString::fromUtf8(m_process.readAllStandardError()).trimmed().section('\n', -1);
    exitCode == 126 ? setState("available", "Authentication was cancelled.")
                    : setState("failed", detail.isEmpty() ? "The update could not be installed." : detail);
}

void Updater::restart()
{
    const QString program = m_kind == dockyard::InstallKind::AppImage ? qEnvironmentVariable("APPIMAGE")
                                                                      : QCoreApplication::applicationFilePath();
    if (QProcess::startDetached(program, {}))
        QCoreApplication::quit();
}

void Updater::openPage()
{
    QDesktopServices::openUrl(m_release.page.isValid() ? m_release.page
                                                       : QUrl("https://github.com/" + dockyard::appRepository() + "/releases"));
}

void Updater::setState(const QString &state, const QString &message)
{
    m_state = state;
    m_message = message;
    m_progress = 0;
    emit changed();
    // The network stack is only kept while something is in flight, which keeps the idle app light.
    if (m_network && state != "checking" && state != "downloading") {
        m_network->deleteLater();
        m_network = nullptr;
    }
}
