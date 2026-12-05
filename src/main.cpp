#include <QApplication>
#include <QIcon>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QtQml>
#include <QQuickStyle>

#include "appinfo.h"
#include "appsettings.h"
#include "cleaner.h"
#include "composemodel.h"
#include "containermodel.h"
#include "daemoncontrol.h"
#include "filtermodel.h"
#include "iconprovider.h"
#include "inspector.h"
#include "linemodel.h"
#include "liveupdates.h"
#include "notifier.h"
#include "resourcemodel.h"
#include "trayicon.h"
#include "updater.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.setApplicationName("Dockyard");
    app.setApplicationVersion(dockyard::appVersion());
    app.setDesktopFileName("dockyard");
    app.setWindowIcon(QIcon(":/qt/qml/Dockyard/dockyard.svg"));

    // Fusion follows the system light or dark palette.
    QQuickStyle::setStyle("Fusion");

    AppSettings settings;
    ContainerModel containers;
    ComposeModel compose;
    compose.setScanEnabled(settings.scanHome());
    QObject::connect(&settings, &AppSettings::scanHomeChanged, &compose, [&] {
        compose.setScanEnabled(settings.scanHome());
    });
    ResourceModel images(dockyard::Resource::Images);
    ResourceModel volumes(dockyard::Resource::Volumes);
    ResourceModel networks(dockyard::Resource::Networks);
    dockyard::DaemonControl daemon;
    Inspector inspector;
    Cleaner cleaner;
    Updater updater(settings);
    TrayIcon tray(app.windowIcon(), dockyard::appDescription());
    tray.setVisible(settings.trayEnabled());
    QObject::connect(&settings, &AppSettings::trayEnabledChanged, &tray, [&] { tray.setVisible(settings.trayEnabled()); });
    inspector.logFeed()->setTail(settings.logLines());
    QObject::connect(&settings, &AppSettings::logLinesChanged, &inspector, [&] {
        inspector.logFeed()->setTail(settings.logLines());
    });

    qmlRegisterType<FilterModel>("Dockyard.Ui", 1, 0, "FilterModel");
    qmlRegisterType<LineModel>("Dockyard.Ui", 1, 0, "LineModel");

    QQmlApplicationEngine engine;
    engine.addImageProvider("icons", new IconProvider);
    QQmlContext *context = engine.rootContext();
    context->setContextProperty("appDescription", dockyard::appDescription());
    context->setContextProperty("appSettings", &settings);
    context->setContextProperty("containerModel", &containers);
    context->setContextProperty("composeModel", &compose);
    context->setContextProperty("imageModel", &images);
    context->setContextProperty("volumeModel", &volumes);
    context->setContextProperty("networkModel", &networks);
    context->setContextProperty("daemonControl", &daemon);
    context->setContextProperty("inspector", &inspector);
    context->setContextProperty("cleaner", &cleaner);
    context->setContextProperty("logFeed", inspector.logFeed());
    context->setContextProperty("statsFeed", inspector.statsFeed());
    context->setContextProperty("tray", &tray);
    context->setContextProperty("updater", &updater);

    const auto refreshAll = [&] {
        containers.refresh();
        compose.refresh();
        images.refresh();
        volumes.refresh();
        networks.refresh();
    };
    QObject::connect(&daemon, &dockyard::DaemonControl::succeeded, &app, refreshAll);
    LiveUpdates live;
    live.watch("container", [&] { containers.refresh(); compose.refresh(); });
    live.watch("image", [&] { images.refresh(); });
    live.watch("volume", [&] { volumes.refresh(); });
    live.watch("network", [&] { networks.refresh(); });
    QObject::connect(&live, &LiveUpdates::resync, &app, refreshAll);
    QObject::connect(&settings, &AppSettings::dockerContextChanged, &app, [&] {
        inspector.close();
        live.start();
        refreshAll();
    });
    QObject::connect(&live, &LiveUpdates::event, &inspector, &Inspector::handleEvent);
    Notifier notifier;
    QObject::connect(&live, &LiveUpdates::event, &notifier, &Notifier::handleEvent);
    QObject::connect(&compose, &ComposeModel::commandFinished, &notifier, &Notifier::composeFinished);
    QObject::connect(&notifier, &Notifier::notify, &tray, [&](const QString &title, const QString &message, bool warning) {
        if (settings.notifications() && settings.trayEnabled())
            tray.showMessage(title, message, warning);
    });
    QObject::connect(&updater, &Updater::available, &tray, [&](const QString &version) {
        if (settings.trayEnabled())
            tray.showMessage("Dockyard " + version + " is available", "Open Settings to install it.", false);
    });
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed,
                     &app, [] { QCoreApplication::exit(1); }, Qt::QueuedConnection);

    engine.loadFromModule("Dockyard", "Main");
    refreshAll();
    live.start();
    return app.exec();
}
