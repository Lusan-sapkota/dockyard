#include "composemodel.h"

#include <QDir>
#include <algorithm>
#include <QtConcurrent>

using dockyard::ComposeProject;

static QString stateOf(const ComposeProject &p)
{
    if (p.hidden)
        return "hidden";
    if (p.total == 0)
        return "none";
    return p.running == p.total ? "running" : p.running == 0 ? "stopped" : "partial";
}

static QString summaryOf(const ComposeProject &p)
{
    if (p.total == 0)
        return QStringLiteral("Not started");
    if (p.running == 0)
        return QStringLiteral("Stopped");
    return QStringLiteral("%1 of %2 running").arg(p.running).arg(p.total);
}

ComposeModel::ComposeModel(QString registryFile, QObject *parent)
    : QAbstractListModel(parent), m_registry(std::move(registryFile))
{
    connect(&m_client, &dockyard::DockerClient::containersReady, this, [this](const QList<dockyard::Container> &list) {
        m_containers = list;
        rebuild();
    });
    connect(&m_client, &dockyard::DockerClient::failed, this, [this] {
        m_containers.clear();
        rebuild();
    });
    connect(&m_runner, &dockyard::ComposeRunner::output, this, [this](const QString &text) {
        m_output += text;
        emit outputChanged();
    });
    connect(&m_runner, &dockyard::ComposeRunner::finished, this, [this](bool ok) {
        emit busyChanged();
        setMessage(ok ? QString() : QStringLiteral("The command failed, see the output below."));
        emit commandFinished(m_runningProject, m_runningCommand, ok);
    });
    connect(&m_scan, &QFutureWatcher<QStringList>::finished, this, [this] {
        m_scanned = m_scanEnabled ? m_scan.result() : QStringList();
        emit scanningChanged();
        rebuild();
    });
    rebuild();
    rescan();
}

void ComposeModel::setScanEnabled(bool enabled)
{
    m_scanEnabled = enabled;
    if (enabled) {
        rescan();
    } else {
        m_scanned.clear();
        rebuild();
    }
}

void ComposeModel::rescan()
{
    if (scanning() || !m_scanEnabled)
        return;
    // Four levels below the home folder covers the usual layout of project folders.
    m_scan.setFuture(QtConcurrent::run(dockyard::scanForComposeProjects, QDir::homePath(), 4));
    emit scanningChanged();
}

int ComposeModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : m_projects.size();
}

QVariant ComposeModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() >= m_projects.size())
        return {};
    const ComposeProject &p = m_projects.at(index.row());
    switch (role) {
    case NameRole: return p.name;
    case PathRole: return p.path;
    case StateRole: return stateOf(p);
    case SummaryRole: return summaryOf(p);
    case RegisteredRole: return p.registered;
    case HiddenRole: return p.hidden;
    }
    return {};
}

QHash<int, QByteArray> ComposeModel::roleNames() const
{
    return {{NameRole, "name"}, {PathRole, "path"}, {StateRole, "projectState"},
            {SummaryRole, "summary"}, {RegisteredRole, "registered"}, {HiddenRole, "hidden"}};
}

void ComposeModel::refresh()
{
    m_client.listContainers();
}

void ComposeModel::addFolder(const QUrl &folder)
{
    const QString path = QDir::cleanPath(folder.toLocalFile());
    if (dockyard::findComposeFile(path).isEmpty()) {
        setMessage(QStringLiteral("No compose file was found in that folder."));
        return;
    }
    setMessage({});
    m_registry.add(path);
    rebuild();
}

void ComposeModel::remove(int row)
{
    if (row < 0 || row >= m_projects.size())
        return;
    m_registry.remove(m_projects.at(row).path);
    rebuild();
}

void ComposeModel::setHidden(int row, bool hidden)
{
    if (row < 0 || row >= m_projects.size())
        return;
    m_registry.setHidden(m_projects.at(row).path, hidden);
    rebuild();
}

void ComposeModel::up(int row)
{
    run(row, {"up", "-d"});
}

void ComposeModel::down(int row)
{
    // Without -v, down keeps named volumes, so data survives.
    run(row, {"down"});
}

void ComposeModel::action(int row, const QString &name)
{
    static const QStringList allowed = {"restart", "stop", "kill"};
    if (allowed.contains(name))
        run(row, {name});
}

QVariantMap ComposeModel::projectAt(const QString &path) const
{
    for (int row = 0; row < m_projects.size(); ++row) {
        if (m_projects.at(row).path == path)
            return {{"row", row}, {"state", data(index(row), StateRole)}, {"hidden", m_projects.at(row).hidden}};
    }
    return {{"row", -1}};
}

QVariantMap ComposeModel::projectNamed(const QString &composeName) const
{
    QString path;
    for (const dockyard::Container &c : m_containers) {
        if (c.composeProject == composeName && !c.composeDir.isEmpty())
            path = c.composeDir;
    }
    for (const ComposeProject &p : m_projects) {
        if (path.isEmpty() ? dockyard::defaultComposeName(p.path) == composeName : p.path == path)
            return {{"path", p.path}, {"name", p.name}};
    }
    return {};
}

void ComposeModel::run(int row, const QStringList &args)
{
    if (busy() || row < 0 || row >= m_projects.size())
        return;
    const QString path = m_projects.at(row).path;
    if (!QDir(path).exists()) {
        setMessage(QStringLiteral("The folder %1 no longer exists.").arg(path));
        return;
    }
    m_output.clear();
    emit outputChanged();
    setMessage({});
    m_runningProject = m_projects.at(row).name;
    m_runningCommand = args.first();
    m_runner.run(path, args);
    emit busyChanged();
}

void ComposeModel::rebuild()
{
    const auto projects = dockyard::buildProjects(m_registry.paths(), m_scanned, m_registry.hiddenPaths(), m_containers);
    if (!projects.isEmpty() && std::ranges::equal(m_projects, projects, {}, &ComposeProject::path, &ComposeProject::path)) {
        m_projects = projects;
        emit dataChanged(index(0), index(rowCount() - 1));
        return;
    }
    beginResetModel();
    m_projects = projects;
    endResetModel();
}

void ComposeModel::setMessage(const QString &message)
{
    if (m_message == message)
        return;
    m_message = message;
    emit messageChanged();
}
