#pragma once

#include <QString>
#include <QStringList>

namespace dockyard {

// Keeps the folders of registered compose projects in a JSON file.
class ProjectRegistry
{
public:
    explicit ProjectRegistry(QString filePath);

    static QString defaultFilePath();
    QStringList paths() const { return m_paths; }
    QStringList hiddenPaths() const { return m_hidden; }
    bool add(const QString &path);
    void setHidden(const QString &path, bool hidden);
    void remove(const QString &path);

private:
    void load();
    void save() const;

    QString m_filePath;
    QStringList m_paths;
    QStringList m_hidden;
};

}
