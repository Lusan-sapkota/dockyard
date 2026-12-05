#pragma once

#include <QCryptographicHash>
#include <QFile>
#include <QObject>
#include <QProcess>
#include <QTimer>

#include "release.h"

class AppSettings;
class QNetworkAccessManager;
class QNetworkReply;

// Finds signed releases on GitHub and installs them the way this copy of Dockyard was installed.
class Updater : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString state READ state NOTIFY changed)
    Q_PROPERTY(QString latest READ latest NOTIFY changed)
    Q_PROPERTY(QString message READ message NOTIFY changed)
    Q_PROPERTY(int progress READ progress NOTIFY changed)
    Q_PROPERTY(bool canInstall READ canInstall NOTIFY changed)
public:
    explicit Updater(AppSettings &settings, QObject *parent = nullptr);

    QString state() const { return m_state; }
    QString latest() const { return m_release.version; }
    QString message() const { return m_message; }
    int progress() const { return m_progress; }
    bool canInstall() const { return !m_asset.isEmpty(); }

    Q_INVOKABLE void check() { fetchRelease(false); }
    Q_INVOKABLE void install();
    Q_INVOKABLE void restart();
    Q_INVOKABLE void openPage();

signals:
    void changed();
    void available(const QString &version);

private:
    void checkIfDue();
    void fetchRelease(bool quiet);
    void onRelease(QNetworkReply *reply, bool quiet);
    void fetchSignature();
    void download();
    void finishDownload(QNetworkReply *reply);
    void apply();
    void onInstalled(int exitCode);
    QNetworkReply *get(const QUrl &url);
    QString downloadPath() const;
    void setState(const QString &state, const QString &message = {});

    AppSettings &m_settings;
    QNetworkAccessManager *m_network = nullptr;
    QTimer m_daily;
    dockyard::InstallKind m_kind;
    dockyard::Release m_release;
    QString m_asset;
    QByteArray m_sums;
    QByteArray m_expected;
    QFile m_file;
    QCryptographicHash m_hash{QCryptographicHash::Sha256};
    QProcess m_process;
    QString m_state = QStringLiteral("idle");
    QString m_message;
    int m_progress = 0;
};
