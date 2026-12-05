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
QString demuxLogs(const QByteArray &raw);
QString keepTail(const QString &text, qsizetype maxChars);

}
