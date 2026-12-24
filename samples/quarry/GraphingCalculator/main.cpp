// Graphing Calculator: a scientific calculator, a 2D graph of up to three functions, and a 3D
// surface. A Qt Quick port of the PeroxIDE sample of the same name.
//   appGraphingCalculator [--calc "5!/(2π)"]... [--3d ["x*y/5"]]
#include <QGuiApplication>
#include <QIcon>
#include <QQmlApplicationEngine>

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    QGuiApplication::setApplicationName(QStringLiteral("Graphing Calculator"));
    QGuiApplication::setWindowIcon(QIcon(QStringLiteral(":/qt/qml/GraphingCalculator/icons/app-icon.svg")));

    QStringList calculations;
    QString surface;
    bool withSurface = false;
    const QStringList args = QGuiApplication::arguments();
    for (int i = 1; i < args.size(); ++i) {
        const bool value = i + 1 < args.size() && !args.at(i + 1).startsWith(QLatin1String("--"));
        if (args.at(i) == u"--calc" && value) {
            calculations << args.at(++i);
        } else if (args.at(i) == u"--3d") {
            withSurface = true;
            if (value)
                surface = args.at(++i);
        }
    }

    QQmlApplicationEngine engine;
    engine.setInitialProperties({{QStringLiteral("startCalculations"), calculations},
                                 {QStringLiteral("startSurface"), surface},
                                 {QStringLiteral("startWithSurface"), withSurface}});
    QObject::connect(
        &engine, &QQmlApplicationEngine::objectCreationFailed, &app,
        [] { QCoreApplication::exit(-1); }, Qt::QueuedConnection);
    engine.loadFromModule("GraphingCalculator", "Main");
    return app.exec();
}
