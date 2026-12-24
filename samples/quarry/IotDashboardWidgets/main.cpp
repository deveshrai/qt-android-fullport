// IoT Dashboard: tiles for the sensors and switches behind an MQTT broker, an explorer of
// every topic, alerts, and a demo home to try it without a broker. The Qt Widgets twin of
// the Qt Quick sample of the same name.
//   IotDashboardWidgets [--page dashboard|explorer|alerts|settings] [--warm SECONDS] [--broker HOST --topics FILTERS]
#include "mainwindow.h"

#include "hub.h"
#include "kit.h"

#include <QApplication>
#include <QCommandLineParser>
#include <QIcon>

static void setLook()
{
    kit::Colors c;
    c.dark = true;
    c.window = QColor(0x0f, 0x14, 0x1c);
    c.ink = QColor(0xe2, 0xe8, 0xf0);
    c.base = QColor(0x18, 0x20, 0x2c);
    c.alternate = QColor(0x1c, 0x25, 0x33);
    c.button = QColor(0x22, 0x2c, 0x3b);
    c.accent = QColor(0x38, 0xbd, 0xf8);
    c.onAccent = QColor(0x0f, 0x14, 0x1c);
    c.muted = QColor(0x7b, 0x8a, 0xa1);
    c.line = QColor(0x33, 0x41, 0x55);
    kit::setup(c);
}

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    QApplication::setApplicationName(QStringLiteral("IoT Dashboard Widgets"));
    QApplication::setOrganizationName(QStringLiteral("Quarry"));
    QApplication::setWindowIcon(QIcon(QStringLiteral(":/icons/app-icon.svg")));
    setLook();

    QCommandLineParser args;
    args.addHelpOption();
    args.addOption({QStringLiteral("page"), QStringLiteral("Open on a page."), QStringLiteral("page")});
    args.addOption({QStringLiteral("warm"), QStringLiteral("Run the demo home this many seconds ahead first."), QStringLiteral("seconds")});
    args.addOption({QStringLiteral("broker"), QStringLiteral("Connect to a broker (host, host:port, mqtts://host)."), QStringLiteral("url")});
    args.addOption({QStringLiteral("topics"), QStringLiteral("The topics to follow with --broker."), QStringLiteral("filters")});
    args.process(a);

    Hub hub;
    MainWindow w(&hub);
    const QStringList pages{QStringLiteral("dashboard"), QStringLiteral("explorer"), QStringLiteral("alerts"), QStringLiteral("settings")};
    w.showPage(qMax(0, int(pages.indexOf(args.value(QStringLiteral("page")).toLower()))));
    if (args.isSet(QStringLiteral("broker")))
        hub.setBroker({{QStringLiteral("demo"), false}, {QStringLiteral("host"), args.value(QStringLiteral("broker"))},
                       {QStringLiteral("topics"), args.value(QStringLiteral("topics"))}});
    if (args.isSet(QStringLiteral("warm")))
        hub.warm(args.value(QStringLiteral("warm")).toInt());
    w.show();
    return QApplication::exec();
}
