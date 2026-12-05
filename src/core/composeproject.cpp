#include "composeproject.h"

#include <QDir>
#include <QMap>

namespace dockyard {

QString projectName(const QString &path)
{
    static const QStringList generic = {"deploy", "localhost", "localhost-deployment", "docker", "compose",
                                        "prod", "dev", "uat", "backend", "frontend"};
    const QStringList parts = QDir::cleanPath(path).split('/', Qt::SkipEmptyParts);
    int first = parts.size() - 1;
    while (first > 0 && generic.contains(parts[first].toLower()))
        first--;
    return parts.mid(first).join('/');
}

QString defaultComposeName(const QString &path)
{
    QString name = QDir(path).dirName().toLower();
    name.removeIf([](QChar c) { return !(c.isDigit() || (c >= 'a' && c <= 'z') || c == '_' || c == '-'); });
    return name;
}

QString findComposeFile(const QString &dir)
{
    for (const char *name : {"compose.yaml", "compose.yml", "docker-compose.yaml", "docker-compose.yml"}) {
        if (QFile::exists(QDir(dir).filePath(name)))
            return QString::fromLatin1(name);
    }
    return {};
}

static void scanDir(const QDir &dir, int depth, QStringList &found)
{
    static const QStringList skipped = {"node_modules", "vendor", "build", "target", "dist", "venv", "snap", "__pycache__"};
    if (!findComposeFile(dir.path()).isEmpty())
        found.append(dir.path());
    if (depth == 0)
        return;
    const QFileInfoList children = dir.entryInfoList(QDir::Dirs | QDir::NoDotAndDotDot | QDir::NoSymLinks);
    for (const QFileInfo &child : children) {
        if (!skipped.contains(child.fileName()))
            scanDir(QDir(child.filePath()), depth - 1, found);
    }
}

QStringList scanForComposeProjects(const QString &root, int maxDepth)
{
    QStringList found;
    scanDir(QDir(root), maxDepth, found);
    return found;
}

QList<ComposeProject> buildProjects(const QStringList &registered, const QStringList &scanned,
                                    const QStringList &hidden, const QList<Container> &containers)
{
    QMap<QString, ComposeProject> byPath;
    for (const QString &path : scanned)
        byPath[path] = {projectName(path), path, 0, 0, false};
    for (const QString &path : registered)
        byPath[path] = {projectName(path), path, 0, 0, true};
    for (const Container &c : containers) {
        if (c.composeDir.isEmpty())
            continue;
        ComposeProject &p = byPath[c.composeDir];
        if (p.path.isEmpty()) {
            p.name = projectName(c.composeDir);
            p.path = c.composeDir;
        }
        p.total++;
        p.running += c.state == "running";
    }
    for (ComposeProject &p : byPath)
        p.hidden = hidden.contains(p.path);
    QList<ComposeProject> result = byPath.values();
    // Projects with something running come first, then alphabetical.
    std::sort(result.begin(), result.end(), [](const auto &a, const auto &b) {
        if ((a.running > 0) != (b.running > 0))
            return a.running > 0;
        return a.name.toLower() < b.name.toLower();
    });
    return result;
}

}
