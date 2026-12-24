// Music Player: a music and podcast player, made with Qt Widgets and Qt Multimedia. The twin
// of the Qt Quick sample of the same name.
//   --page albums|songs|podcasts|settings   open on a page
//   --album N   an album (--play plays it);   --show N   a podcast;   --now   Now Playing
#include "mainwindow.h"

#include "kit.h"

#include <QApplication>
#include <QCommandLineParser>
#include <QIcon>

static void setLook()
{
    kit::Colors c;
    c.dark = true;
    c.window = QColor(0x0d, 0x0e, 0x12);
    c.ink = QColor(0xf1, 0xf2, 0xf5);
    c.base = QColor(0x12, 0x13, 0x18);
    c.alternate = QColor(0x15, 0x17, 0x1d);
    c.button = QColor(0x23, 0x25, 0x2e);
    c.accent = QColor(0xf4, 0x3f, 0x5e);
    c.onAccent = Qt::white;
    c.muted = QColor(0x9c, 0xa0, 0xad);
    c.line = QColor(0x26, 0x28, 0x33);
    // Round buttons and fields; the sidebar's are flat, and the current page's lit.
    kit::setup(c, QStringLiteral(R"(
QPushButton { background: #1a1c23; border: none; border-radius: %1px; padding: %2px %3px; min-height: %6px; font-weight: 600; }
QPushButton#unfollow { color: #f43f5e; }
QPushButton:hover { background: #23252e; }
QPushButton[primary="true"]:hover { background: #fb5a76; }
QLineEdit { background: #1a1c23; border-radius: %1px; padding: %4px %3px; }
QFrame#sidebar { background: #121318; border-right: 1px solid #262833; }
QFrame#sidebar QPushButton { background: transparent; color: #9ca0ad; text-align: left; border-radius: %5px; padding: %3px; font-weight: 400; }
QFrame#sidebar QPushButton:hover { background: #1a1c23; }
QFrame#sidebar QPushButton:checked { background: #23252e; color: #f1f2f5; font-weight: 600; }
QLabel#logo { background: #f43f5e; color: white; border-radius: %5px; }
QListView { background: transparent; border: none; }
)").arg(kit::em(1.25)).arg(kit::em(0.6)).arg(kit::em(0.8)).arg(kit::em(0.55)).arg(kit::em(0.6)).arg(kit::em(1.35)));
}

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    QApplication::setApplicationName(QStringLiteral("Music Player Widgets"));
    QApplication::setOrganizationName(QStringLiteral("Quarry"));
    QApplication::setWindowIcon(QIcon(QStringLiteral(":/icons/app-icon.svg")));
    setLook();

    QCommandLineParser args;
    args.addHelpOption();
    args.addOptions({{QStringLiteral("page"), QStringLiteral("Open on a page"), QStringLiteral("name")},
                     {QStringLiteral("album"), QStringLiteral("Open an album"), QStringLiteral("n")},
                     {QStringLiteral("show"), QStringLiteral("Open a podcast"), QStringLiteral("n")},
                     {QStringLiteral("now"), QStringLiteral("Open Now Playing")},
                     {QStringLiteral("play"), QStringLiteral("Play the album opened with --album")}});
    args.process(a);

    MainWindow w;
    Music *music = w.music();
    const QStringList pages{QStringLiteral("albums"), QStringLiteral("songs"), QStringLiteral("podcasts"), QStringLiteral("settings")};
    if (args.isSet(QStringLiteral("page")))
        w.showPage(int(qMax<qsizetype>(0, pages.indexOf(args.value(QStringLiteral("page"))))));
    if (args.isSet(QStringLiteral("album"))) {
        w.showPage(MainWindow::Albums);
        music->setOpenAlbum(args.value(QStringLiteral("album")).toInt());
    }
    if (args.isSet(QStringLiteral("show"))) {
        const int show = args.value(QStringLiteral("show")).toInt();
        w.showPage(MainWindow::Podcasts);
        // The sample show may still be being read on a first run.
        QObject::connect(music, &Music::showsChanged, music, [music, show] {
            if (music->openShow() < 0 && music->shows().size() > show)
                music->setOpenShow(show);
        }, Qt::SingleShotConnection);
        music->setOpenShow(show);
    }
    if (args.isSet(QStringLiteral("play")))
        music->playAlbum(false);
    w.showNow(args.isSet(QStringLiteral("now")));
    w.show();
    return QApplication::exec();
}
