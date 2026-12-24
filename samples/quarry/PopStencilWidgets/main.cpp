// Pop Stencil: give it a picture and it finds the subject, turns it into pop art, and traces
// it into an SVG and a set of stencils to cut and spray. The Qt Widgets twin of the Qt Quick
// sample of the same name; the subject finder runs on ggml (llama.cpp's tensor library).
//   --open FILE                          open a picture (--sample: the bundled flower)
//   --view original|subject|pop|stencils
//   --palette N (0–5)  --tones N (2–5)  --grid 1  --whole 1
#include "mainwindow.h"

#include "kit.h"

#include <QApplication>
#include <QCommandLineParser>
#include <QIcon>

static void setLook()
{
    kit::Colors c;
    c.dark = true;
    c.window = QColor(0x0e, 0x0d, 0x12);
    c.ink = QColor(0xf4, 0xf3, 0xf7);
    c.base = QColor(0x12, 0x11, 0x16);
    c.alternate = QColor(0x1a, 0x19, 0x1f);
    c.button = QColor(0x21, 0x20, 0x27);
    c.accent = QColor(0xff, 0x3d, 0x8b);
    c.onAccent = Qt::white;
    c.muted = QColor(0x9b, 0x99, 0xa8);
    c.line = QColor(0x2a, 0x29, 0x31);
    // Pink to orange: the main actions and the mark.
    kit::setup(c, QStringLiteral(R"(
QPushButton { min-height: %1px; }
QPushButton[primary="true"] { background: qlineargradient(x1:0, y1:0, x2:1, y2:0, stop:0 #ff3d8b, stop:1 #ff8a3d); border: none; border-radius: %2px; font-weight: bold; }
QPushButton[primary="true"]:pressed { background: qlineargradient(x1:0, y1:0, x2:1, y2:0, stop:0 #e0306f, stop:1 #e07530); }
QPushButton[primary="true"]:disabled { background: #3a2530; color: #9b99a8; }
QLabel#logo, QLabel#phoneLogo, QLabel#welcomeLogo { background: qlineargradient(x1:0, y1:0, x2:1, y2:0, stop:0 #ff3d8b, stop:1 #ff8a3d); color: white; border-radius: %3px; }
QLabel[section="true"] { color: #8d8b99; font-weight: 600; font-size: %4px; margin-top: %5px; }
QFrame#sidebar, QFrame#phoneBar, QFrame#exportBar { background: #16151b; }
QFrame#sidebar { border-right: 1px solid #24232a; } QFrame#exportBar { border-top: 1px solid #24232a; }
QFrame#previewBox { background: #0b0a0f; border: 1px solid #1f1e25; border-radius: %6px; }
QListView { background: transparent; border: none; }
)").arg(kit::em(1.35)).arg(kit::em(0.9)).arg(kit::em(0.6)).arg(kit::em(0.8)).arg(kit::em(0.5)).arg(kit::em(0.9)));
}

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    QApplication::setApplicationName(QStringLiteral("Pop Stencil Widgets"));
    QApplication::setOrganizationName(QStringLiteral("Quarry"));
    QApplication::setWindowIcon(QIcon(QStringLiteral(":/icons/app-icon.svg")));
    setLook();

    QCommandLineParser args;
    args.addHelpOption();
    for (const char *o : {"open", "view", "palette", "tones", "grid", "whole"})
        args.addOption({QString::fromLatin1(o), QString::fromLatin1(o), QStringLiteral("value")});
    args.addOption({QStringLiteral("sample"), QStringLiteral("Open the sample picture")});
    args.process(a);

    MainWindow w;
    Studio *studio = w.studio();
    const QStringList views{QStringLiteral("original"), QStringLiteral("subject"), QStringLiteral("pop"), QStringLiteral("stencils")};
    if (args.isSet(QStringLiteral("view")))
        studio->setView(std::max<qsizetype>(0, views.indexOf(args.value(QStringLiteral("view")))));
    if (args.isSet(QStringLiteral("palette")))
        studio->setPalette(args.value(QStringLiteral("palette")).toInt());
    if (args.isSet(QStringLiteral("tones")))
        studio->setTones(args.value(QStringLiteral("tones")).toInt());
    if (args.value(QStringLiteral("grid")) == QLatin1String("1"))
        studio->setGrid(true);
    if (args.value(QStringLiteral("whole")) == QLatin1String("1"))
        studio->setCutOut(false);
    if (args.isSet(QStringLiteral("open")))
        studio->open(QUrl::fromLocalFile(args.value(QStringLiteral("open"))));
    else if (args.isSet(QStringLiteral("sample")))
        studio->openSample();
    w.show();
    return QApplication::exec();
}
