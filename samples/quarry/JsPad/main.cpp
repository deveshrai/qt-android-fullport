// JS Pad: a small JavaScript editor with syntax highlighting and a console that runs your
// code (Qt's QJSEngine). A Qt Widgets port of the PeroxIDE sample of the same name.
//   JsPad [file.js] [--run]      JsPad --example Fibonacci --run
#include "mainwindow.h"

#include <QAbstractItemView>
#include <QApplication>
#include <QCommandLineParser>
#include <QPlainTextEdit>
#include <QScroller>
#include <QStyleFactory>

int main(int argc, char *argv[])
{
#ifdef Q_OS_ANDROID
    // Menus in the window, as on the desktop. (Qt's native Android action bar overlaps the
    // top of the window when it first appears: the toolbar hides under it and taps land
    // on the wrong widgets.)
    QCoreApplication::setAttribute(Qt::AA_DontUseNativeMenuBar);
#endif
    QApplication app(argc, argv);
    QApplication::setApplicationName(QStringLiteral("JS Pad"));
    QApplication::setOrganizationName(QStringLiteral("Quarry"));
    QApplication::setStyle(QStyleFactory::create(QStringLiteral("Fusion")));
    // A dark theme everywhere, whatever the system's.
    QPalette dark;
    dark.setColor(QPalette::Window, QColor(0x23, 0x24, 0x2b));
    dark.setColor(QPalette::WindowText, QColor(0xd8, 0xdb, 0xe2));
    dark.setColor(QPalette::Base, QColor(0x1e, 0x1f, 0x25));
    dark.setColor(QPalette::AlternateBase, QColor(0x2a, 0x2c, 0x35));
    dark.setColor(QPalette::Text, QColor(0xd8, 0xdb, 0xe2));
    dark.setColor(QPalette::Button, QColor(0x2a, 0x2c, 0x35));
    dark.setColor(QPalette::ButtonText, QColor(0xd8, 0xdb, 0xe2));
    dark.setColor(QPalette::Highlight, QColor(0x3b, 0x5b, 0xa5));
    dark.setColor(QPalette::HighlightedText, Qt::white);
    dark.setColor(QPalette::ToolTipBase, QColor(0x2a, 0x2c, 0x35));
    dark.setColor(QPalette::ToolTipText, QColor(0xd8, 0xdb, 0xe2));
    dark.setColor(QPalette::PlaceholderText, QColor(0x6b, 0x70, 0x80));
    dark.setColor(QPalette::Disabled, QPalette::Text, QColor(0x6b, 0x70, 0x80));
    dark.setColor(QPalette::Disabled, QPalette::ButtonText, QColor(0x6b, 0x70, 0x80));
    QApplication::setPalette(dark);

    QCommandLineParser args;
    args.addHelpOption();
    args.addPositionalArgument(QStringLiteral("file"), QStringLiteral("A JavaScript file to open."));
    args.addOption({QStringLiteral("example"), QStringLiteral("Open an example."), QStringLiteral("name")});
    args.addOption({QStringLiteral("run"), QStringLiteral("Run it straight away.")});
    args.process(app);

    MainWindow window;
    if (!args.positionalArguments().isEmpty())
        window.openFile(args.positionalArguments().first());
    else if (args.isSet(QStringLiteral("example")))
        window.openExample(args.value(QStringLiteral("example")));
    window.show();
    if (args.isSet(QStringLiteral("run")))
        window.run();

#ifdef Q_OS_ANDROID
    // Qt Widgets doesn't scroll with a finger by itself: let a drag scroll the console.
    // (The editor keeps drag-to-select; it scrolls by its scroll bar and the keyboard.)
    for (QPlainTextEdit *view : window.findChildren<QPlainTextEdit *>()) {
        if (view->isReadOnly())
            QScroller::grabGesture(view->viewport(), QScroller::LeftMouseButtonGesture);
    }
#endif
    return app.exec();
}
