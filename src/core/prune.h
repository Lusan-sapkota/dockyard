#pragma once

#include <QByteArray>
#include <QStringList>

namespace dockyard {

struct PrunePlan {
    int count = 0;
    qint64 bytes = 0;
    QStringList names;
};

// What the prune API of kind (images, containers or volumes) would remove, read from GET /system/df.
PrunePlan planPrune(const QString &kind, const QByteArray &diskUsageJson);
bool isPrunable(const QString &kind);

}
