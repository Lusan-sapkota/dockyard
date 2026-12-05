#include <QApplication>
#include <QIcon>
#include <QQmlContext>
#include <QQmlApplicationEngine>
#include <QQuickStyle>

#include "appinfo.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.setApplicationName("Dockyard");
    app.setApplicationVersion(dockyard::appVersion());

    app.setDesktopFileName("dockyard");
    app.setWindowIcon(QIcon(":/qt/qml/Dockyard/dockyard.svg"));

    // Fusion follows the system light or dark palette.
    QQuickStyle::setStyle("Fusion");

    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty("appDescription", dockyard::appDescription());
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed,
                     &app, [] { QCoreApplication::exit(1); }, Qt::QueuedConnection);
    engine.loadFromModule("Dockyard", "Main");
    return app.exec();
}
