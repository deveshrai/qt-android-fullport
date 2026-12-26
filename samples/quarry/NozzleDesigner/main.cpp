// Nozzle Designer: design a rocket engine's nozzle from its propellant, chamber pressure,
// size and expansion; see it in 2D, in 3D and as a flow; export it for CAD or a 3D printer.
// A Qt Quick port of PeroxIDE's nozzle-designer sample.
//   --view 0|1|2 (profile, 3D, flow)   --cluster N   --altitude KM
//   --export DIR    write the STL, STEP and contour CSV there, then quit
#include "designer.h"

#include <QCommandLineParser>
#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQuickStyle>
#include <QStyleHints>

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    QGuiApplication::setApplicationName(QStringLiteral("Nozzle Designer"));
    QGuiApplication::setOrganizationName(QStringLiteral("Quarry"));
    QQuickStyle::setStyle(QStringLiteral("Basic"));
    // The app is dark whatever the system is: so are the title bar, and Android's status bar.
    app.styleHints()->setColorScheme(Qt::ColorScheme::Dark);

    QCommandLineParser args;
    args.addHelpOption();
    for (const char *o : {"view", "cluster", "altitude", "export"})
        args.addOption({QString::fromLatin1(o), QString::fromLatin1(o), QStringLiteral("value")});
    args.process(app);

    QQmlApplicationEngine engine;
    if (args.isSet(QStringLiteral("view")))
        engine.setInitialProperties({{QStringLiteral("startView"), args.value(QStringLiteral("view")).toInt()}});
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed, &app,
                     [] { QCoreApplication::exit(-1); }, Qt::QueuedConnection);
    engine.loadFromModule("NozzleDesigner", "Main");
    if (Designer *d = engine.singletonInstance<Designer *>("NozzleDesigner", "Designer")) {
        if (args.isSet(QStringLiteral("cluster"))) d->setProperty("cluster", args.value(QStringLiteral("cluster")).toInt());
        if (args.isSet(QStringLiteral("altitude"))) d->setProperty("altitude", args.value(QStringLiteral("altitude")).toDouble());
        if (args.isSet(QStringLiteral("export")))
            return d->exportTo(args.value(QStringLiteral("export"))) ? 0 : 1;
    }
    return app.exec();
}
