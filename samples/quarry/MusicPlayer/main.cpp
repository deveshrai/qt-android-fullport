// Music Player: a music and podcast player, made with Qt Quick and Qt Multimedia. A port of
// PeroxIDE's music-player sample.
//   --page albums|songs|podcasts|settings   open on a page
//   --album N   an album (--play plays it);   --show N   a podcast;   --now   Now Playing
#include "music.h"

#include <QCommandLineParser>
#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QStyleHints>

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    QGuiApplication::setApplicationName(QStringLiteral("Music Player"));
    QGuiApplication::setOrganizationName(QStringLiteral("Quarry"));
    // A dark app: on Android this also makes the status bar's icons light.
    QGuiApplication::styleHints()->setColorScheme(Qt::ColorScheme::Dark);

    QCommandLineParser args;
    args.addHelpOption();
    args.addOptions({{QStringLiteral("page"), QStringLiteral("Open on a page"), QStringLiteral("name")},
                     {QStringLiteral("album"), QStringLiteral("Open an album"), QStringLiteral("n")},
                     {QStringLiteral("show"), QStringLiteral("Open a podcast"), QStringLiteral("n")},
                     {QStringLiteral("now"), QStringLiteral("Open Now Playing")},
                     {QStringLiteral("play"), QStringLiteral("Play the album opened with --album")}});
    args.process(app);

    QQmlApplicationEngine engine;
    engine.addImageProvider(QStringLiteral("cover"), new CoverProvider);
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed, &app, [] { QCoreApplication::exit(1); },
                     Qt::QueuedConnection);
    engine.loadFromModule("MusicPlayer", "Main");
    if (engine.rootObjects().isEmpty())
        return 1;
    QObject *window = engine.rootObjects().constFirst();
    auto *music = engine.singletonInstance<Music *>("MusicPlayer", "Music");
    const QStringList pages = {"albums", "songs", "podcasts", "settings"};
    if (args.isSet("page")) window->setProperty("page", std::max<qsizetype>(0, pages.indexOf(args.value("page"))));
    if (args.isSet("album")) { window->setProperty("page", 0); music->setOpenAlbum(args.value("album").toInt()); }
    if (args.isSet("show")) {
        window->setProperty("page", 2);
        // The sample show may still be being read on a first run.
        const int n = args.value("show").toInt();
        QObject::connect(music, &Music::showsChanged, music, [music, n] { if (music->openShow() < 0 && music->shows().size() > n) music->setOpenShow(n); });
        music->setOpenShow(n);
    }
    if (args.isSet("now")) window->setProperty("nowOpen", true);
    if (args.isSet("play")) music->playAlbum(false);
    return app.exec();
}
