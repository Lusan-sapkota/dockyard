#include "cleaner.h"

#include <QLocale>

#include "prune.h"

Cleaner::Cleaner(QObject *parent) : QObject(parent)
{
    connect(&m_client, &dockyard::DockerClient::diskUsageReady, this, [this](const QByteArray &json) {
        const QString kind = m_kind;
        const dockyard::PrunePlan plan = dockyard::planPrune(kind, json);
        setKind({});
        emit previewed(kind, plan.count, QLocale().formattedDataSize(plan.bytes), plan.names.join(", "));
    });
    connect(&m_client, &dockyard::DockerClient::pruned, this, [this](const QString &kind, qint64 reclaimed) {
        setKind({});
        emit pruned(kind, QLocale().formattedDataSize(reclaimed));
    });
    connect(&m_client, &dockyard::DockerClient::failed, this, [this](const QString &message) {
        setKind({});
        emit failed(message);
    });
}

void Cleaner::preview(const QString &kind)
{
    if (busy() || !dockyard::isPrunable(kind))
        return;
    setKind(kind);
    m_client.diskUsage();
}

void Cleaner::prune(const QString &kind)
{
    if (busy() || !dockyard::isPrunable(kind))
        return;
    setKind(kind);
    m_client.prune(kind);
}

void Cleaner::setKind(const QString &kind)
{
    m_kind = kind;
    emit busyChanged();
}
