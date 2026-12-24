// Weather: the weather for your places, in a dark design whose sky follows the weather. The
// Qt Widgets twin of the Qt Quick sample of the same name.   WeatherWidgets [--page radar]
#include "kit.h"
#include "service.h"
#include "window.h"

#include <QApplication>
#include <QCommandLineParser>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QApplication::setApplicationName(QStringLiteral("Weather Widgets"));
    QApplication::setOrganizationName(QStringLiteral("Quarry"));
    QCommandLineParser args;
    args.addHelpOption();
    args.addOption({QStringLiteral("page"), QStringLiteral("Open on a page: overview, alerts, radar, airports, history, settings."), QStringLiteral("page")});
    args.process(app);

    kit::Colors c;
    c.dark = true;
    c.window = QColor(0x0b, 0x12, 0x20);
    c.ink = QColor(0xe5, 0xe7, 0xeb);
    c.base = QColor(0x11, 0x18, 0x27);
    c.alternate = QColor(0x16, 0x20, 0x33);
    c.button = QColor(0x1f, 0x29, 0x37);
    c.accent = QColor(0x38, 0xbd, 0xf8);
    c.onAccent = QColor(0x0b, 0x12, 0x20);
    c.muted = QColor(0x7b, 0x8a, 0xa1);
    c.line = QColor(0x33, 0x41, 0x55);
    kit::setup(c);

    Service service;
    Window window(&service);
    window.showPage(args.value(QStringLiteral("page")));
    window.show();
    return app.exec();
}
