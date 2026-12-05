#pragma once

#include <QJsonObject>
#include <QMap>
#include <QString>
#include <QUrl>

namespace dockyard {

struct Release
{
    QString version;
    QUrl page;
    QMap<QString, QUrl> assets;
};

enum class InstallKind { AppImage, Deb, Rpm, Other };

Release parseRelease(const QJsonObject &json);
bool isNewer(const QString &candidate, const QString &current);
InstallKind installKind();
QString assetFor(InstallKind kind, const QStringList &names);
QByteArray checksumFor(const QByteArray &sums, const QString &name);
bool verifySignature(const QByteArray &data, const QByteArray &signature, const QByteArray &publicKeyPem);

}
