#pragma once

#include <QJsonObject>

namespace dockyard {

struct ContainerStats {
    double cpuPercent = 0;
    qint64 memoryUsed = 0;
    qint64 memoryLimit = 0;
};

// Reads one sample of GET /containers/{id}/stats the way docker stats computes it.
ContainerStats parseStats(const QJsonObject &sample);

}
