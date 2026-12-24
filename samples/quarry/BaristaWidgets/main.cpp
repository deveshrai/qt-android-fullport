// Barista: the touch panel of an espresso machine, in Qt Widgets. The Widgets twin of the
// Qt Quick sample Barista.   BaristaWidgets [--drink Mocha] [--size large] [--brew]
#include "kit.h"
#include "window.h"

#include <QApplication>
#include <QCommandLineParser>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QApplication::setApplicationName(QStringLiteral("Barista Widgets"));
    QApplication::setOrganizationName(QStringLiteral("Quarry"));

    QCommandLineParser args;
    args.addHelpOption();
    args.addOption({QStringLiteral("drink"), QStringLiteral("Pick a drink, e.g. Mocha."), QStringLiteral("name")});
    args.addOption({QStringLiteral("size"), QStringLiteral("small, medium or large."), QStringLiteral("size")});
    args.addOption({QStringLiteral("brew"), QStringLiteral("Start brewing straight away.")});
    args.process(app);

    kit::Colors c;
    c.window = QColor(0xf6, 0xf1, 0xeb);
    c.ink = QColor(0x3b, 0x2a, 0x20);
    c.base = Qt::white;
    c.alternate = QColor(0xf1, 0xeb, 0xe4);
    c.button = QColor(0xef, 0xe7, 0xde);
    c.accent = QColor(0xc2, 0x41, 0x0c);
    c.onAccent = Qt::white;
    c.muted = QColor(0x8a, 0x7b, 0x6f);
    c.line = QColor(0xe0, 0xd5, 0xca);
    kit::setup(c);

    Window window;
    if (args.isSet(QStringLiteral("drink")))
        window.pickDrink(args.value(QStringLiteral("drink")));
    if (args.isSet(QStringLiteral("size")))
        window.pickSize(args.value(QStringLiteral("size")));
    if (args.isSet(QStringLiteral("brew")))
        window.brew();
    window.show();
    return app.exec();
}
