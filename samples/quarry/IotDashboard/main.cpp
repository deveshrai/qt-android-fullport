// IoT Dashboard: tiles for the sensors and switches behind an MQTT broker, an explorer of
// every topic, alerts, and a demo home to try it without a broker. A Qt Quick port of the
// PeroxIDE sample.   appIotDashboard [--page dashboard|explorer|alerts|settings] [--warm SECONDS] [--broker HOST --topics FILTERS]
#include "hub.h"

#include <QCommandLineParser>
#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQuickStyle>

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    QGuiApplication::setApplicationName(QStringLiteral("IoT Dashboard"));
    QGuiApplication::setOrganizationName(QStringLiteral("Quarry"));
    QQuickStyle::setStyle(QStringLiteral("Basic"));
    QCommandLineParser args;
    args.addOption({QStringLiteral("page"), QStringLiteral("Open on a page."), QStringLiteral("page")});
    args.addOption({QStringLiteral("warm"), QStringLiteral("Run the demo home this many seconds ahead first."), QStringLiteral("seconds")});
    args.addOption({QStringLiteral("broker"), QStringLiteral("Connect to a broker (host, host:port, mqtts://host)."), QStringLiteral("url")});
    args.addOption({QStringLiteral("topics"), QStringLiteral("The topics to follow with --broker."), QStringLiteral("filters")});
    args.process(app);

    QQmlApplicationEngine engine;
    engine.setInitialProperties({{QStringLiteral("startPage"), args.value(QStringLiteral("page"))}});
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed, &app, [] { QCoreApplication::exit(1); }, Qt::QueuedConnection);
    engine.loadFromModule("IotDashboard", "Main");
    if (args.isSet(QStringLiteral("broker")))
        engine.singletonInstance<Hub *>("IotDashboard", "Hub")->setBroker({{QStringLiteral("demo"), false}, {QStringLiteral("host"), args.value(QStringLiteral("broker"))},
                                                                          {QStringLiteral("topics"), args.value(QStringLiteral("topics"))}});
    if (args.isSet(QStringLiteral("warm")))
        engine.singletonInstance<Hub *>("IotDashboard", "Hub")->warm(args.value(QStringLiteral("warm")).toInt());
    return app.exec();
}
