// Track Explorer: GPX and FIT activities on a map and in 3D, with their profile, splits and
// heart-rate zones. The Qt Widgets twin of the Qt Quick sample of the same name.
//   TrackExplorerWidgets [--page activities|map|3d|settings] [--open N] [--cursor 0..1] [--offline]
#include "mainwindow.h"

#include "kit.h"
#include "library.h"
#include "tiles.h"

#include <QApplication>
#include <QCommandLineParser>
#include <QIcon>

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    QApplication::setApplicationName(QStringLiteral("Track Explorer Widgets"));
    QApplication::setOrganizationName(QStringLiteral("Quarry"));
    QApplication::setWindowIcon(QIcon(QStringLiteral(":/icons/app-icon.svg")));
    QCommandLineParser args;
    args.addHelpOption();
    args.addOption({QStringLiteral("page"), QStringLiteral("Open on a page."), QStringLiteral("page")});
    args.addOption({QStringLiteral("open"), QStringLiteral("Open the Nth activity (1 is the newest)."), QStringLiteral("n")});
    args.addOption({QStringLiteral("cursor"), QStringLiteral("Put the profile's cursor this far along (0 to 1)."), QStringLiteral("fraction")});
    args.addOption({QStringLiteral("offline"), QStringLiteral("Fetch no tiles this time.")});
    args.process(a);
    if (args.isSet(QStringLiteral("offline")))
        Tiles::instance()->setOffline(true);

    kit::Colors c;
    c.window = QColor(0xf8, 0xfa, 0xfc);
    c.ink = QColor(0x0f, 0x17, 0x2a);
    c.base = Qt::white;
    c.alternate = QColor(0xf1, 0xf5, 0xf9);
    c.button = QColor(0xe2, 0xe8, 0xf0);
    c.accent = QColor(0xea, 0x58, 0x0c);
    c.onAccent = Qt::white;
    c.muted = QColor(0x64, 0x74, 0x8b);
    c.line = QColor(0xd5, 0xdc, 0xe6);
    kit::setup(c, QStringLiteral("QFrame#sidebar { background: white; border: none; border-right: 1px solid #e2e8f0; } QListWidget { background: transparent; border: none; }"));

    MainWindow w;
    w.openActivity(qMax(1, args.value(QStringLiteral("open")).toInt()) - 1);
    const QStringList pages{QStringLiteral("activities"), QStringLiteral("map"), QStringLiteral("3d"), QStringLiteral("settings")};
    if (const int page = int(pages.indexOf(args.value(QStringLiteral("page")).toLower())); page >= 0)
        w.showPage(MainWindow::Page(page));
    if (args.isSet(QStringLiteral("cursor")))
        w.setMarker(w.library()->nearest(args.value(QStringLiteral("cursor")).toDouble()));
    w.show();
    return QApplication::exec();
}
