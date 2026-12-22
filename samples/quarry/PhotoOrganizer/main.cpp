// Photo Organizer: the photos in your folders as one library, by month. A Qt Quick port of
// PeroxIDE's photo-organizer sample.
//   --page albums|duplicates|settings   open on a page
//   --album N                           open an album (1 is Favourites)
//   --view N                            open the Nth photo (--details 1: its details)
//   --dups 1                            look for copies
#include "library.h"
#include "icons.h"
#include "thumbs.h"

#include <QCommandLineParser>
#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQuickStyle>

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    QGuiApplication::setApplicationName(QStringLiteral("Photo Organizer"));
    QGuiApplication::setOrganizationName(QStringLiteral("Quarry"));
    QQuickStyle::setStyle(QStringLiteral("Basic"));

    QCommandLineParser args;
    args.addHelpOption();
    for (const char *o : {"page", "album", "view", "details", "dups"})
        args.addOption({QString::fromLatin1(o), QString::fromLatin1(o), QStringLiteral("value")});
    args.process(app);

    QQmlApplicationEngine engine;
    engine.addImageProvider(QStringLiteral("thumbs"), new ThumbProvider);
    engine.addImageProvider(QStringLiteral("icon"), new IconProvider);
    engine.setInitialProperties({{QStringLiteral("startPage"), args.value(QStringLiteral("page"))},
                                 {QStringLiteral("startAlbum"), args.value(QStringLiteral("album")).toInt()},
                                 {QStringLiteral("startView"), args.value(QStringLiteral("view")).toInt()},
                                 {QStringLiteral("startDetails"), args.value(QStringLiteral("details")) == QLatin1String("1")},
                                 {QStringLiteral("startDups"), args.value(QStringLiteral("dups")) == QLatin1String("1")}});
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed, &app,
                     [] { QCoreApplication::exit(-1); }, Qt::QueuedConnection);
    engine.loadFromModule("PhotoOrganizer", "Main");
    return app.exec();
}
