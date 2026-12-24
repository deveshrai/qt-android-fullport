// Nozzle Designer: a rocket engine's chamber and nozzle from a few numbers, with its
// performance, a 3D model and exports for CAD. The Qt Widgets twin of the Qt Quick sample of
// the same name.
//   --view N (0 profile, 1 3D, 2 flow)   --cluster N   --altitude KM
//   --export FOLDER   write the STL, STEP and CSV files and quit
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
    c.accent = QColor(0x38, 0xbd, 0xf8);
    c.onAccent = QColor(0x05, 0x20, 0x3a);
    c.muted = QColor(0x8b, 0x97, 0xa8);
    c.line = QColor(0x24, 0x32, 0x4a);
    kit::setup(c, QStringLiteral(R"(
QFrame#sidebar, QFrame#details, QFrame#phoneBar { background: #0f1726; }
QFrame#viewBox { background: #0b1322; border: 1px solid #1f2b3f; border-radius: %1px; }
QFrame#viewBox[phone="true"] { border: none; border-radius: 0; }
QFrame#modelPage { background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #101b2e, stop:1 #080d18); border-radius: %1px; }
QLabel[section="true"] { color: #38bdf8; font-weight: bold; font-size: %2px; }
)").arg(kit::em(0.7)).arg(kit::em(0.8)));
}

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    QApplication::setApplicationName(QStringLiteral("Nozzle Designer"));
    QApplication::setOrganizationName(QStringLiteral("Quarry"));
    QApplication::setWindowIcon(QIcon(QStringLiteral(":/icons/app-icon.svg")));
    setLook();

    QCommandLineParser args;
    args.addHelpOption();
    for (const char *o : {"view", "cluster", "altitude", "export"})
        args.addOption({QString::fromLatin1(o), QString::fromLatin1(o), QStringLiteral("value")});
    args.process(a);

    MainWindow w;
    Designer::Inputs inputs = w.designer()->inputs();
    if (args.isSet(QStringLiteral("cluster")))
        inputs.cluster = args.value(QStringLiteral("cluster")).toInt();
    if (args.isSet(QStringLiteral("altitude")))
        inputs.altitude = args.value(QStringLiteral("altitude")).toDouble();
    w.setInputs(inputs);
    if (args.isSet(QStringLiteral("export")))
        return w.designer()->exportTo(args.value(QStringLiteral("export"))) ? 0 : 1;
    w.showView(args.value(QStringLiteral("view")).toInt());
    w.show();
    return QApplication::exec();
}
