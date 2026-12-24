// Graphing Calculator: a scientific calculator, a 2D graph of up to three functions, and a 3D
// surface. The Qt Widgets twin of the Qt Quick sample of the same name.
//   GraphingCalculatorWidgets [--calc "5!/(2π)"]... [--3d ["x*y/5"]]
#include "mainwindow.h"

#include "kit.h"

#include <QApplication>
#include <QIcon>

static void setLook()
{
    kit::Colors c;
    c.dark = true;
    c.window = QColor(0x0b, 0x0e, 0x13);
    c.ink = QColor(0xee, 0xf1, 0xf6);
    c.base = QColor(0x0d, 0x10, 0x16);
    c.alternate = QColor(0x0d, 0x10, 0x16);
    c.button = QColor(0x2a, 0x30, 0x3b);
    c.accent = QColor(0x4a, 0x7b, 0xff);
    c.onAccent = Qt::white;
    c.muted = QColor(0x7f, 0x8a, 0xa0);
    c.line = QColor(0x2a, 0x31, 0x3d);
    // The keys, by their role in the form.
    kit::setup(c, QStringLiteral(R"(
QPushButton[role] { border-color: #22ffffff; padding: 0; font-weight: 500; }
QPushButton[role="digit"] { font-size: %1px; font-weight: 600; }
QPushButton[role="digit"]:hover { background: #333a47; } QPushButton[role="digit"]:pressed { background: #3a4150; color: white; }
QPushButton[role="fn"] { background: #1e232d; color: #b8c2d4; } QPushButton[role="fn"]:hover { background: #2a303c; } QPushButton[role="fn"]:pressed { background: #333a48; }
QPushButton[role="op"] { background: #272d39; color: #8fb4ff; } QPushButton[role="op"]:hover { background: #323a49; } QPushButton[role="op"]:pressed { background: #3a4252; }
QPushButton[role="clear"] { background: #44242a; color: #ff9a9a; } QPushButton[role="clear"]:hover { background: #5a2a30; } QPushButton[role="clear"]:pressed { background: #6b2b31; }
QPushButton[role="accent"] { background: #4a7bff; color: white; font-weight: 600; } QPushButton[role="accent"]:hover { background: #5b8cff; } QPushButton[role="accent"]:pressed { background: #3563d6; }
QFrame#display { background: qlineargradient(x1:0, y1:0, x2:0, y2:1, stop:0 #0e1219, stop:1 #0a0d12); border: 1px solid #1cffffff; border-radius: 12px; }
QFrame#surfaceBox { background: #0a0d12; border: 1px solid #1cffffff; border-radius: 12px; }
QFrame[field="true"] { background: #0d1016; border: 1px solid #2a313d; border-radius: 10px; }
QFrame[field="true"][wrong="true"] { border-color: #ff6b6b; }
QFrame[field="true"] QLineEdit { background: transparent; border: none; }
QListWidget { background: transparent; border: none; } QListWidget::item { padding: %2px; border-radius: 6px; } QListWidget::item:hover { background: #10ffffff; }
QListWidget::item:selected { background: #18ffffff; color: #eef1f6; }
)").arg(kit::em(1.05)).arg(kit::em(0.35)));
}

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    QApplication::setApplicationName(QStringLiteral("Graphing Calculator"));
    QApplication::setOrganizationName(QStringLiteral("Quarry"));
    QApplication::setWindowIcon(QIcon(QStringLiteral(":/icons/app-icon.svg")));
    setLook();

    MainWindow w;
    const QStringList args = QApplication::arguments();
    for (int i = 1; i < args.size(); ++i) {
        const bool value = i + 1 < args.size() && !args.at(i + 1).startsWith(QLatin1String("--"));
        if (args.at(i) == u"--calc" && value)
            w.calculate(args.at(++i));
        else if (args.at(i) == u"--3d")
            w.showSurface(value ? args.at(++i) : QString());
    }
    w.show();
    return QApplication::exec();
}
