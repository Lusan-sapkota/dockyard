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
    QString composeDir;
};

QList<Container> parseContainers(const QByteArray &json);

}
