#pragma once

#include <QList>
#include <QString>
#include <QStringList>

#include "container.h"

namespace dockyard {

struct ComposeProject {
    QString name;
    QString path;
    int running = 0;
    int total = 0;
    bool registered = false;
    bool hidden = false;
};

QString findComposeFile(const QString &dir);
QString projectName(const QString &path);
// The name docker compose gives a project in path when the file sets none: the folder name, lowercased, other characters dropped.
QString defaultComposeName(const QString &path);
QStringList scanForComposeProjects(const QString &root, int maxDepth);
QList<ComposeProject> buildProjects(const QStringList &registered, const QStringList &scanned,
                                    const QStringList &hidden, const QList<Container> &containers);

}
