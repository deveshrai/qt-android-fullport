// Point Cloud Studio: turn a 3D scan's points into a mesh you can 3D print. A Qt Quick port
// of PeroxIDE's point-cloud sample, with its 3D view drawn by the GPU (QQuickRhiItem).
//   --sample N (0 vase, 1 terrain, 2 knot, 3 pebble)   --file PATH   start with a scan
//   --mesh            and build the mesh
//   --color N         colour the points by: 0 theirs, 1 height, 2 normal, 3 one colour
//   --look N          0 fit, 1 top, 2 front, 3 side, 4 3D
#include "scan.h"

#include <QCommandLineParser>
#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQuickStyle>
#include <QTimer>

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    QGuiApplication::setApplicationName(QStringLiteral("Point Cloud Studio"));
    QGuiApplication::setOrganizationName(QStringLiteral("Quarry"));
    QQuickStyle::setStyle(QStringLiteral("Basic"));

    QCommandLineParser args;
    args.addHelpOption();
    for (const char *o : {"sample", "file", "color", "look"})
        args.addOption({QString::fromLatin1(o), QString::fromLatin1(o), QStringLiteral("value")});
    args.addOption({QStringLiteral("mesh"), QStringLiteral("Build the mesh")});
    args.process(app);

    QQmlApplicationEngine engine;
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed, &app,
                     [] { QCoreApplication::exit(-1); }, Qt::QueuedConnection);
    engine.loadFromModule("PointCloud", "Main");

    if (Scan *scan = engine.singletonInstance<Scan *>("PointCloud", "Scan")) {
        const bool mesh = args.isSet(QStringLiteral("mesh"));
        if (args.isSet(QStringLiteral("color"))) scan->setColorMode(args.value(QStringLiteral("color")).toInt());
        if (args.isSet(QStringLiteral("file"))) scan->openFile(QUrl::fromLocalFile(args.value(QStringLiteral("file"))), mesh);
        else if (args.isSet(QStringLiteral("sample"))) scan->loadSample(args.value(QStringLiteral("sample")).toInt(), mesh);
        if (args.isSet(QStringLiteral("look"))) {
            const int side = args.value(QStringLiteral("look")).toInt();
            QObject::connect(scan, &Scan::loaded, scan, [scan, side] { QTimer::singleShot(0, scan, [scan, side] { scan->look(side); }); });
        }
    }
    return app.exec();
}
