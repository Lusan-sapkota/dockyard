#pragma once

#include <QAbstractListModel>
#include <QFutureWatcher>
#include <QUrl>

#include "composeproject.h"
#include "composerunner.h"
#include "dockerclient.h"
#include "projectregistry.h"

class ComposeModel : public QAbstractListModel
{
    Q_OBJECT
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(bool scanning READ scanning NOTIFY scanningChanged)
    Q_PROPERTY(QString output READ output NOTIFY outputChanged)
    Q_PROPERTY(QString message READ message NOTIFY messageChanged)
public:
    enum Role { NameRole = Qt::UserRole + 1, PathRole, StateRole, SummaryRole, RegisteredRole, HiddenRole };

    explicit ComposeModel(QString registryFile = dockyard::ProjectRegistry::defaultFilePath(), QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    bool busy() const { return m_runner.busy(); }
    bool scanning() const { return m_scan.isRunning(); }
    QString output() const { return m_output; }
    QString message() const { return m_message; }

    Q_INVOKABLE void refresh();
    void setScanEnabled(bool enabled);
    Q_INVOKABLE void rescan();
    Q_INVOKABLE void addFolder(const QUrl &folder);
    Q_INVOKABLE void remove(int row);
    Q_INVOKABLE void setHidden(int row, bool hidden);
    Q_INVOKABLE void up(int row);
    Q_INVOKABLE void down(int row);
    // name is restart, stop or kill.
    Q_INVOKABLE void action(int row, const QString &name);
    Q_INVOKABLE QVariantMap projectAt(const QString &path) const;
    // Finds a project by the name docker compose gives it, for volume and network labels.
    Q_INVOKABLE QVariantMap projectNamed(const QString &composeName) const;

signals:
    void busyChanged();
    void scanningChanged();
    void outputChanged();
    void messageChanged();
    void commandFinished(const QString &project, const QString &command, bool ok);

private:
    void rebuild();
    void run(int row, const QStringList &args);
    void setMessage(const QString &message);

    dockyard::ProjectRegistry m_registry;
    dockyard::DockerClient m_client;
    dockyard::ComposeRunner m_runner;
    QFutureWatcher<QStringList> m_scan;
    QStringList m_scanned;
    bool m_scanEnabled = true;
    QList<dockyard::Container> m_containers;
    QList<dockyard::ComposeProject> m_projects;
    QString m_output;
    QString m_message;
    QString m_runningProject;
    QString m_runningCommand;
};
