#include "stats.h"

#include <QJsonArray>

namespace dockyard {

ContainerStats parseStats(const QJsonObject &sample)
{
    const QJsonObject cpu = sample["cpu_stats"].toObject();
    const QJsonObject pre = sample["precpu_stats"].toObject();
    const double cpuDelta = cpu["cpu_usage"]["total_usage"].toDouble() - pre["cpu_usage"]["total_usage"].toDouble();
    const double systemDelta = cpu["system_cpu_usage"].toDouble() - pre["system_cpu_usage"].toDouble();
    int cpus = cpu["online_cpus"].toInt();
    if (cpus == 0)
        cpus = qMax(1, int(cpu["cpu_usage"]["percpu_usage"].toArray().size()));

    const QJsonObject memory = sample["memory_stats"].toObject();
    const QJsonObject details = memory["stats"].toObject();
    // Page cache can be reclaimed, so docker stats leaves it out: inactive_file on cgroup v2, total_inactive_file on v1.
    const qint64 cache = details.contains("inactive_file") ? details["inactive_file"].toInteger() : details["total_inactive_file"].toInteger();

    ContainerStats stats;
    // The first sample has no previous one, so it has no CPU figure yet.
    if (pre["system_cpu_usage"].toDouble() > 0 && systemDelta > 0 && cpuDelta > 0)
        stats.cpuPercent = cpuDelta / systemDelta * cpus * 100.0;
    stats.memoryUsed = qMax<qint64>(0, memory["usage"].toInteger() - cache);
    stats.memoryLimit = memory["limit"].toInteger();
    return stats;
}

}
