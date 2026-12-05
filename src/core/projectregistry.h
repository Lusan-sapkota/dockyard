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
    bool add(const QString &path);
    void remove(const QString &path);

private:
    void load();
    void save() const;

    QString m_filePath;
    QStringList m_paths;
};

}
