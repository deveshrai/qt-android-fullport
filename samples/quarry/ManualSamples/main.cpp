// Manual Samples: every sample of the PeroxIDE manual, done in plain Qt (Widgets), in one
// app: each page shows a sample's code (cut from samples.cpp, which is compiled into the
// app) and a button that runs it. A port of PeroxIDE's manual-samples.
//   --topic N    open on the Nth topic
#include "mainwindow.h"

#include <QApplication>
#include <QCommandLineParser>
#include <QStyleFactory>
#include <QStyleHints>

int main(int argc, char *argv[])
{
#ifdef Q_OS_ANDROID
    // No Android action bar: the app has no menus, and the space is the window's.
    QCoreApplication::setAttribute(Qt::AA_DontUseNativeMenuBar);
#endif
    QApplication app(argc, argv);
    QApplication::setApplicationName(QStringLiteral("Manual Samples"));
    QApplication::setOrganizationName(QStringLiteral("Quarry"));
    QApplication::setStyle(QStyleFactory::create(QStringLiteral("Fusion")));
    // A light app: on Android this also makes the status bar's icons dark.
    QGuiApplication::styleHints()->setColorScheme(Qt::ColorScheme::Light);
    QPalette pal = QApplication::palette();
    pal.setColor(QPalette::Window, QColor(241, 245, 249));
    pal.setColor(QPalette::Base, Qt::white);
    pal.setColor(QPalette::Text, QColor(15, 23, 42));
    pal.setColor(QPalette::WindowText, QColor(15, 23, 42));
    pal.setColor(QPalette::Button, QColor(248, 250, 252));
    pal.setColor(QPalette::ButtonText, QColor(15, 23, 42));
    pal.setColor(QPalette::Highlight, QColor(79, 70, 229));
    pal.setColor(QPalette::HighlightedText, Qt::white);
    QApplication::setPalette(pal);

    QCommandLineParser args;
    args.addHelpOption();
    args.addOption({QStringLiteral("topic"), QStringLiteral("Open on a topic"), QStringLiteral("n")});
    args.process(app);

    MainWindow w;
    if (args.isSet(QStringLiteral("topic")))
        w.showTopic(args.value(QStringLiteral("topic")).toInt());
    w.show();
    return app.exec();
}
