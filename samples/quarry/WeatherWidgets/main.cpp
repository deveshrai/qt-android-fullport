// Weather: the weather for your places, in a dark design whose sky follows the weather. The
// Qt Widgets twin of the Qt Quick sample of the same name.   WeatherWidgets [--page radar]
#include "mainwindow.h"

#include "kit.h"
#include "service.h"

#include <QApplication>
#include <QCommandLineParser>
#include <QIcon>

static void setLook()
{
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
    kit::setup(c, QStringLiteral(R"(
QFrame#sidebar, QScrollArea#strip { background: #0f172a; }
QLabel#error { background: #7f1d1d; color: white; }
)"));
}

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    QApplication::setApplicationName(QStringLiteral("Weather Widgets"));
    QApplication::setOrganizationName(QStringLiteral("Quarry"));
    QApplication::setWindowIcon(QIcon(QStringLiteral(":/icons/app-icon.svg")));
    setLook();

    QCommandLineParser args;
    args.addHelpOption();
    args.addOption({QStringLiteral("page"), QStringLiteral("Open on a page: overview, alerts, radar, airports, history, settings."), QStringLiteral("page")});
    args.process(a);

    Service service;
    MainWindow w(&service);
    w.showPage(args.value(QStringLiteral("page")));
    w.show();
    return QApplication::exec();
}
