// Track Explorer: runs, rides, hikes and walks from GPX and FIT files, on a map and in 3D.
// A Qt Quick port of the PeroxIDE sample.
//   appTrackExplorer [--page activities|map|3d|settings] [--open N] [--cursor 0.4] [--offline]
#include "library.h"
#include "tiles.h"

#include <QCommandLineParser>
#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQuickStyle>

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    QGuiApplication::setApplicationName(QStringLiteral("Track Explorer"));
    QGuiApplication::setOrganizationName(QStringLiteral("Quarry"));
    QQuickStyle::setStyle(QStringLiteral("Basic"));
    QCommandLineParser args;
    args.addOption({QStringLiteral("page"), QStringLiteral("Open on a page."), QStringLiteral("page")});
    args.addOption({QStringLiteral("open"), QStringLiteral("Open the Nth activity (1 is the newest)."), QStringLiteral("n")});
    args.addOption({QStringLiteral("cursor"), QStringLiteral("Put the profile's cursor this far along (0 to 1)."), QStringLiteral("fraction")});
    args.addOption({QStringLiteral("offline"), QStringLiteral("Fetch no tiles this time.")});
    args.process(app);
    if (args.isSet(QStringLiteral("offline")))
        Tiles::instance()->setOffline(true);

    QQmlApplicationEngine engine;
    engine.setInitialProperties({{QStringLiteral("startPage"), args.value(QStringLiteral("page"))},
                                 {QStringLiteral("startOpen"), args.value(QStringLiteral("open")).toInt()},
                                 {QStringLiteral("startCursor"), args.isSet(QStringLiteral("cursor")) ? args.value(QStringLiteral("cursor")).toDouble() : -1.0}});
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed, &app, [] { QCoreApplication::exit(1); }, Qt::QueuedConnection);
    engine.loadFromModule("TrackExplorer", "Main");
    return app.exec();
}
