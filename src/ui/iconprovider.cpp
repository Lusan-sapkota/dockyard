#include "iconprovider.h"

#include <QColor>
#include <QFile>
#include <QPainter>
#include <QSvgRenderer>

QImage IconProvider::requestImage(const QString &id, QSize *size, const QSize &requestedSize)
{
    const QStringList parts = id.split('/');
    const QColor color("#" + (parts.size() > 1 ? parts[1] : QStringLiteral("ffffff")));
    QFile file(":/qt/qml/Dockyard/icons/" + parts[0] + ".svg");
    if (!file.open(QIODevice::ReadOnly))
        return {};

    // The bundled icons are drawn in white, so the color is swapped in the source.
    QSvgRenderer renderer(file.readAll().replace("#FFFFFF", color.name().toLatin1()));
    const QSize target = requestedSize.isValid() ? requestedSize : QSize(48, 48);
    QImage image(target, QImage::Format_ARGB32_Premultiplied);
    image.fill(Qt::transparent);
    QPainter painter(&image);
    painter.setOpacity(color.alphaF());
    renderer.render(&painter);
    *size = target;
    return image;
}
