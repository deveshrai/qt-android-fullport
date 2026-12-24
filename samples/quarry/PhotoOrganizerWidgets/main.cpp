// Photo Organizer: the photos in your folders as one library, by month. The Qt Widgets twin of
// the Qt Quick sample of the same name.
//   --page library|albums|duplicates|settings   open on a page
//   --album N                                   open an album (1 is the favorites)
//   --view N                                    open the Nth photo (--details 1: its details)
//   --dups 1                                    look for copies
#include "mainwindow.h"

#include "kit.h"

#include <QApplication>
#include <QCommandLineParser>
#include <QIcon>

static void setLook()
{
    kit::Colors c;
    c.window = Qt::white;
    c.ink = QColor(0x11, 0x18, 0x27);
    c.base = Qt::white;
    c.alternate = QColor(0xf9, 0xfa, 0xfb);
    c.button = Qt::white;
    c.accent = QColor(0x25, 0x63, 0xeb);
    c.onAccent = Qt::white;
    c.muted = QColor(0x6b, 0x72, 0x80);
    c.line = QColor(0xd1, 0xd5, 0xdb);
    // Plain, primary (blue), danger (red), dark on the viewer's black, and its round arrows.
    kit::setup(c, QStringLiteral(R"(
QPushButton { font-weight: 600; min-height: %1px; }
QPushButton[danger="true"] { background: #dc2626; color: white; border: none; } QPushButton[danger="true"]:pressed { background: #b91c1c; } QPushButton[danger="true"]:disabled { background: #eba9a9; }
QPushButton[dark="true"] { background: #27272a; color: white; border: none; padding: %5px %6px; } QPushButton[dark="true"]:hover { background: #333338; } QPushButton[dark="true"]:pressed, QPushButton[dark="true"]:checked { background: #3f3f46; }
QPushButton[arrow="true"] { background: #33ffffff; border: none; border-radius: %2px; padding: 0; min-width: %3px; min-height: %3px; } QPushButton[arrow="true"]:pressed { background: #59ffffff; }
QFrame#sidebar { background: #f9fafb; border-right: 1px solid #e5e7eb; }
QFrame#sidebar QPushButton { background: transparent; border: none; text-align: left; color: #374151; font-weight: 400; padding: %4px; }
QFrame#sidebar QPushButton:hover { background: #f3f4f6; } QFrame#sidebar QPushButton:checked { background: #e0e7ff; color: #1e3a8a; font-weight: 600; }
QScrollArea#details { background: #18181b; } QWidget#detailsContents { background: #18181b; }
QListView { background: transparent; border: none; } QListWidget::item:hover { background: #f3f4f6; }
)").arg(kit::em(1.3)).arg(kit::em(1.1) - 1).arg(kit::em(2.2)).arg(kit::em(0.55)).arg(kit::em(0.35)).arg(kit::em(0.5)));
}

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    QApplication::setApplicationName(QStringLiteral("Photo Organizer Widgets"));
    QApplication::setOrganizationName(QStringLiteral("Quarry"));
    QApplication::setWindowIcon(QIcon(QStringLiteral(":/icons/app-icon.svg")));
    setLook();

    QCommandLineParser args;
    args.addHelpOption();
    for (const char *o : {"page", "album", "view", "details", "dups"})
        args.addOption({QString::fromLatin1(o), QString::fromLatin1(o), QStringLiteral("value")});
    args.process(a);

    MainWindow w;
    const QStringList pages{QStringLiteral("library"), QStringLiteral("albums"), QStringLiteral("duplicates"), QStringLiteral("settings")};
    w.showPage(int(qMax<qsizetype>(0, pages.indexOf(args.value(QStringLiteral("page")).toLower()))));
    if (const int album = args.value(QStringLiteral("album")).toInt(); album > 0)
        w.openAlbum(album - 1);
    w.show();
    if (const int photo = args.value(QStringLiteral("view")).toInt(); photo > 0)
        w.openPhoto(w.library()->idAt(photo - 1), args.value(QStringLiteral("details")) == QLatin1String("1"));
    if (args.value(QStringLiteral("dups")) == QLatin1String("1")) {
        w.showPage(MainWindow::Duplicates);
        w.library()->findDuplicates();
    }
    return QApplication::exec();
}
