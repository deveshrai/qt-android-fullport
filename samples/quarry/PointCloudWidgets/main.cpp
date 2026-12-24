// Point Cloud Studio: turn a 3D scan's points into a mesh you can 3D print. The Qt Widgets
// twin of the Qt Quick sample of the same name.
//   --sample N (0 vase, 1 terrain, 2 knot, 3 pebble)   --file PATH   start with a scan
//   --mesh            and build the mesh
//   --color N         color the points by: 0 theirs, 1 height, 2 normal, 3 one color
//   --look N          0 fit, 1 top, 2 front, 3 side, 4 3D
#include "mainwindow.h"

#include "kit.h"

#include <QApplication>
#include <QCommandLineParser>
#include <QIcon>

static void setLook()
{
    kit::Colors c;
    c.dark = true;
    c.window = QColor(0x0a, 0x10, 0x1b);
    c.ink = QColor(0xe6, 0xed, 0xf6);
    c.base = QColor(0x0b, 0x13, 0x22);
    c.alternate = QColor(0x0f, 0x17, 0x26);
    c.button = QColor(0x17, 0x22, 0x35);
    c.accent = QColor(0x2d, 0xd4, 0xbf);
    c.onAccent = QColor(0x04, 0x22, 0x1d);
    c.muted = QColor(0x8b, 0x97, 0xa8);
    c.line = QColor(0x24, 0x32, 0x4a);
    kit::setup(c, QStringLiteral(R"(
QFrame#sidebar, QFrame#details, QFrame#phoneBar { background: #0f1726; }
QFrame#viewBox { background: #0c1424; border: 1px solid #1f2b3f; border-radius: %1px; }
QFrame#viewBox[phone="true"] { border: none; border-radius: 0; }
QFrame#busy { background: #e6101a2b; border: 1px solid #24324a; border-radius: %1px; }
QLabel[section="true"] { color: #2dd4bf; font-weight: bold; font-size: %2px; }
QProgressBar { background: #24324a; border: none; border-radius: %3px; max-height: %4px; }
QProgressBar::chunk { background: #2dd4bf; border-radius: %3px; }
)").arg(kit::em(0.7)).arg(kit::em(0.8)).arg(kit::em(0.15)).arg(kit::em(0.3)));
}

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    QApplication::setApplicationName(QStringLiteral("Point Cloud Studio"));
    QApplication::setOrganizationName(QStringLiteral("Quarry"));
    QApplication::setWindowIcon(QIcon(QStringLiteral(":/icons/app-icon.svg")));
    setLook();

    QCommandLineParser args;
    args.addHelpOption();
    for (const char *o : {"sample", "file", "color", "look"})
        args.addOption({QString::fromLatin1(o), QString::fromLatin1(o), QStringLiteral("value")});
    args.addOption({QStringLiteral("mesh"), QStringLiteral("Build the mesh")});
    args.process(a);

    MainWindow w;
    w.show();
    if (args.isSet(QStringLiteral("color")))
        w.scan()->setColorMode(args.value(QStringLiteral("color")).toInt());
    if (args.isSet(QStringLiteral("look")))
        QObject::connect(w.scan(), &Scan::loaded, &w, [&] { w.scan()->look(args.value(QStringLiteral("look")).toInt()); }, Qt::QueuedConnection);
    if (args.isSet(QStringLiteral("file")))
        w.scan()->openFile(QUrl::fromLocalFile(args.value(QStringLiteral("file"))), args.isSet(QStringLiteral("mesh")));
    else if (args.isSet(QStringLiteral("sample")))
        w.scan()->loadSample(args.value(QStringLiteral("sample")).toInt(), args.isSet(QStringLiteral("mesh")));
    return QApplication::exec();
}
