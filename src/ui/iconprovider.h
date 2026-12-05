#pragma once

#include <QQuickImageProvider>

// Serves the bundled SVG icons recolored on demand, as image://icons/<name>/<color>.
class IconProvider : public QQuickImageProvider
{
public:
    IconProvider() : QQuickImageProvider(QQuickImageProvider::Image) {}

    QImage requestImage(const QString &id, QSize *size, const QSize &requestedSize) override;
};
