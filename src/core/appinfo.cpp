#include "appinfo.h"

namespace dockyard {

QString appVersion()
{
    return QStringLiteral(DOCKYARD_VERSION);
}

QString appRepository()
{
    return QStringLiteral("Lusan-sapkota/dockyard");
}

QString appDescription()
{
    return QStringLiteral("Manage all your Docker containers and compose projects in one window.");
}

}
