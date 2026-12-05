#include "release.h"

#include <QFile>
#include <QJsonArray>
#include <QProcess>
#include <QRegularExpression>
#include <QSysInfo>
#include <QVersionNumber>

#include <openssl/evp.h>
#include <openssl/pem.h>

#include <memory>

namespace dockyard {

Release parseRelease(const QJsonObject &json)
{
    Release release;
    release.version = json.value("tag_name").toString().remove(QRegularExpression("^v"));
    release.page = QUrl(json.value("html_url").toString());
    for (const QJsonValue &asset : json.value("assets").toArray()) {
        const QUrl url(asset["browser_download_url"].toString());
        // Only files served by GitHub over https are ever downloaded.
        if (url.scheme() == "https" && url.host() == "github.com")
            release.assets.insert(asset["name"].toString(), url);
    }
    return release;
}

bool isNewer(const QString &candidate, const QString &current)
{
    const QVersionNumber next = QVersionNumber::fromString(candidate);
    return !next.isNull() && next > QVersionNumber::fromString(current);
}

InstallKind installKind()
{
    if (qEnvironmentVariableIsSet("APPIMAGE"))
        return InstallKind::AppImage;
    if (QFile::exists("/var/lib/dpkg/info/dockyard.list"))
        return InstallKind::Deb;
    if (QProcess::execute("rpm", {"-q", "--quiet", "dockyard"}) == 0)
        return InstallKind::Rpm;
    return InstallKind::Other;
}

QString assetFor(InstallKind kind, const QStringList &names)
{
    static const QMap<InstallKind, QString> suffixes = {
        {InstallKind::AppImage, "-x86_64.AppImage"}, {InstallKind::Deb, "_amd64.deb"}, {InstallKind::Rpm, ".x86_64.rpm"}};
    const QString suffix = suffixes.value(kind);
    if (suffix.isEmpty() || QSysInfo::currentCpuArchitecture() != "x86_64")
        return {};
    for (const QString &name : names)
        if (name.endsWith(suffix))
            return name;
    return {};
}

QByteArray checksumFor(const QByteArray &sums, const QString &name)
{
    // Lines look like "<sha256>  <file name>", as sha256sum writes them.
    for (const QByteArray &line : sums.split('\n')) {
        const QList<QByteArray> parts = line.simplified().split(' ');
        if (parts.size() == 2 && parts.at(1).mid(parts.at(1).startsWith('*') ? 1 : 0) == name.toUtf8())
            return parts.at(0).toLower();
    }
    return {};
}

bool verifySignature(const QByteArray &data, const QByteArray &signature, const QByteArray &publicKeyPem)
{
    std::unique_ptr<BIO, decltype(&BIO_free)> bio(BIO_new_mem_buf(publicKeyPem.constData(), int(publicKeyPem.size())), BIO_free);
    std::unique_ptr<EVP_PKEY, decltype(&EVP_PKEY_free)> key(PEM_read_bio_PUBKEY(bio.get(), nullptr, nullptr, nullptr), EVP_PKEY_free);
    std::unique_ptr<EVP_MD_CTX, decltype(&EVP_MD_CTX_free)> context(EVP_MD_CTX_new(), EVP_MD_CTX_free);
    if (!key || !context || EVP_PKEY_id(key.get()) != EVP_PKEY_ED25519)
        return false;
    if (EVP_DigestVerifyInit(context.get(), nullptr, nullptr, nullptr, key.get()) != 1)
        return false;
    const auto *sig = reinterpret_cast<const unsigned char *>(signature.constData());
    const auto *bytes = reinterpret_cast<const unsigned char *>(data.constData());
    return EVP_DigestVerify(context.get(), sig, size_t(signature.size()), bytes, size_t(data.size())) == 1;
}

}
