#pragma once

#include <QByteArray>
#include <QList>
#include <QString>

namespace dockyard {

struct Fact {
    QString label;
    QString value;
};

// kind is container, image, volume or network.
QString inspectPath(const QString &kind, const QString &id);
QList<Fact> summarize(const QString &kind, const QByteArray &json);
QList<Fact> composeFacts(const QString &dir, const QByteArray &containersJson);
QStringList runningContainerIds(const QByteArray &containersJson);

}
