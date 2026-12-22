// Barista: the touch panel of an espresso machine, all in QML. A Qt Quick port of the
// PeroxIDE sample of the same name.   appBarista [--drink Mocha] [--size large] [--brew]
#include <QCommandLineParser>
#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQuickStyle>

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    QGuiApplication::setApplicationName(QStringLiteral("Barista"));
    QGuiApplication::setOrganizationName(QStringLiteral("Quarry"));
    QQuickStyle::setStyle(QStringLiteral("Basic"));

    QCommandLineParser args;
    args.addHelpOption();
    args.addOption({QStringLiteral("drink"), QStringLiteral("Pick a drink, e.g. Mocha."), QStringLiteral("name")});
    args.addOption({QStringLiteral("size"), QStringLiteral("small, medium or large."), QStringLiteral("size")});
    args.addOption({QStringLiteral("brew"), QStringLiteral("Start brewing straight away.")});
    args.process(app);

    QQmlApplicationEngine engine;
    engine.setInitialProperties({{QStringLiteral("startDrink"), args.value(QStringLiteral("drink"))},
                                 {QStringLiteral("startSize"), args.value(QStringLiteral("size"))},
                                 {QStringLiteral("startBrewing"), args.isSet(QStringLiteral("brew"))}});
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed, &app,
                     [] { QCoreApplication::exit(1); }, Qt::QueuedConnection);
    engine.loadFromModule("Barista", "Main");
    return app.exec();
}
