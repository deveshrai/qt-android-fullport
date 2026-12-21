// Notes Vault: notes in a folder of plain Markdown files, written in Markdown and read
// formatted, with [[links]] between them, #tags, search, and changes from other apps.
// A Qt Widgets port of the PeroxIDE sample of the same name.
//   NotesVault [--page notes|tags|settings] [--note "Name"]
#include "mainwindow.h"

#include <QAbstractScrollArea>
#include <QApplication>
#include <QCommandLineParser>
#include <QPlainTextEdit>
#include <QScroller>
#include <QStyleFactory>

int main(int argc, char *argv[])
{
#ifdef Q_OS_ANDROID
    QCoreApplication::setAttribute(Qt::AA_DontUseNativeMenuBar);
#endif
    QApplication app(argc, argv);
    QApplication::setApplicationName(QStringLiteral("Notes Vault"));
    QApplication::setOrganizationName(QStringLiteral("Quarry"));
    QApplication::setStyle(QStyleFactory::create(QStringLiteral("Fusion")));
    QPalette light; // a light design everywhere, whatever the system's
    light.setColor(QPalette::Window, QColor(0xfb, 0xfa, 0xf7));
    light.setColor(QPalette::WindowText, QColor(0x2b, 0x28, 0x23));
    light.setColor(QPalette::Base, Qt::white);
    light.setColor(QPalette::Text, QColor(0x2b, 0x28, 0x23));
    light.setColor(QPalette::Button, QColor(0xf1, 0xee, 0xe8));
    light.setColor(QPalette::ButtonText, QColor(0x2b, 0x28, 0x23));
    light.setColor(QPalette::Highlight, QColor(0xc2, 0x41, 0x0c));
    light.setColor(QPalette::HighlightedText, Qt::white);
    light.setColor(QPalette::Link, QColor(0xc2, 0x41, 0x0c));
    light.setColor(QPalette::PlaceholderText, QColor(0xa8, 0xa2, 0x96));
    QApplication::setPalette(light);

    QCommandLineParser args;
    args.addHelpOption();
    args.addOption({QStringLiteral("page"), QStringLiteral("Open on a page: notes, tags, settings."), QStringLiteral("page")});
    args.addOption({QStringLiteral("note"), QStringLiteral("Open a note."), QStringLiteral("name")});
    args.process(app);

    MainWindow window;
    if (args.isSet(QStringLiteral("note")))
        window.openNamedNote(args.value(QStringLiteral("note")));
    if (args.isSet(QStringLiteral("page")))
        window.showPage(args.value(QStringLiteral("page")));
    window.show();

#ifdef Q_OS_ANDROID
    // Qt Widgets doesn't scroll with a finger by itself: the list, the reading view and the
    // tags scroll by dragging. (The editor keeps drag-to-select.)
    for (QAbstractScrollArea *area : window.findChildren<QAbstractScrollArea *>()) {
        if (!qobject_cast<QPlainTextEdit *>(area))
            QScroller::grabGesture(area->viewport(), QScroller::LeftMouseButtonGesture);
    }
#endif
    return app.exec();
}
