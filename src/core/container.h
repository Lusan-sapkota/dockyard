#pragma once

#include <QByteArray>
#include <QList>
#include <QString>

namespace dockyard {

struct Container {
    QString id;
    QString name;
    QString image;
    QString state;
    QString status;
};

QList<Container> parseContainers(const QByteArray &json);

}
