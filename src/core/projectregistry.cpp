#include "projectregistry.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QStandardPaths>

namespace dockyard {

ProjectRegistry::ProjectRegistry(QString filePath) : m_filePath(std::move(filePath))
{
    load();
}

QString ProjectRegistry::defaultFilePath()
{
    return QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation) + "/projects.json";
}

bool ProjectRegistry::add(const QString &path)
{
    if (m_paths.contains(path))
        return false;
    m_paths.append(path);
    save();
    return true;
}

void ProjectRegistry::setHidden(const QString &path, bool hidden)
{
    if (hidden == m_hidden.contains(path))
        return;
    if (hidden)
        m_hidden.append(path);
    else
        m_hidden.removeAll(path);
    save();
}

void ProjectRegistry::remove(const QString &path)
{
    if (m_paths.removeAll(path) > 0)
        save();
}

void ProjectRegistry::load()
{
    QFile file(m_filePath);
    if (!file.open(QIODevice::ReadOnly))
        return;
    const QJsonObject root = QJsonDocument::fromJson(file.readAll()).object();
    for (const QJsonValue &v : root["projects"].toArray())
        m_paths.append(v.toString());
    for (const QJsonValue &v : root["hidden"].toArray())
        m_hidden.append(v.toString());
}

void ProjectRegistry::save() const
{
    QDir().mkpath(QFileInfo(m_filePath).absolutePath());
    QFile file(m_filePath);
    if (file.open(QIODevice::WriteOnly))
        file.write(QJsonDocument(QJsonObject{{"projects", QJsonArray::fromStringList(m_paths)}, {"hidden", QJsonArray::fromStringList(m_hidden)}}).toJson());
}

}
