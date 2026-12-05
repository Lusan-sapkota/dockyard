#pragma once

#include <QObject>

#include "dockerclient.h"

// Previews and runs the prune API for images, containers or volumes.
class Cleaner : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
public:
    explicit Cleaner(QObject *parent = nullptr);

    bool busy() const { return !m_kind.isEmpty(); }
    // kind is images, containers or volumes.
    Q_INVOKABLE void preview(const QString &kind);
    Q_INVOKABLE void prune(const QString &kind);

signals:
    void busyChanged();
    void previewed(const QString &kind, int count, const QString &size, const QString &names);
    void pruned(const QString &kind, const QString &freed);
    void failed(const QString &message);

private:
    void setKind(const QString &kind);

    dockyard::DockerClient m_client;
    QString m_kind;
};
