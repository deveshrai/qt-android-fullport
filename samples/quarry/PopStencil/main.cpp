// Pop Stencil: give it a picture and it finds the subject, turns it into pop art, and
// traces it into an SVG and a set of stencils to cut and spray. A Qt Quick port of
// PeroxIDE's pop-stencil sample; the subject finder runs on ggml (llama.cpp's tensor library).
//   --open FILE                          open a picture (--sample: the bundled flower)
//   --view original|subject|pop|stencils
//   --palette N (0–5)  --tones N (2–5)  --grid 1  --whole 1
#include "studio.h"

#include <QCommandLineParser>
#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQuickStyle>

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    QGuiApplication::setApplicationName(QStringLiteral("Pop Stencil"));
    QGuiApplication::setOrganizationName(QStringLiteral("Quarry"));
    QQuickStyle::setStyle(QStringLiteral("Basic"));

    QCommandLineParser args;
    args.addHelpOption();
    for (const char *o : {"open", "view", "palette", "tones", "grid", "whole"})
        args.addOption({QString::fromLatin1(o), QString::fromLatin1(o), QStringLiteral("value")});
    args.addOption({QStringLiteral("sample"), QStringLiteral("Open the sample picture")});
    args.process(app);

    QQmlApplicationEngine engine;
    engine.addImageProvider(QStringLiteral("pop"), new PopImages);
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed, &app,
                     [] { QCoreApplication::exit(-1); }, Qt::QueuedConnection);
    engine.loadFromModule("PopStencil", "Main");

    Studio *studio = engine.singletonInstance<Studio *>("PopStencil", "Studio");
    if (studio) {
        const QStringList views{QStringLiteral("original"), QStringLiteral("subject"), QStringLiteral("pop"), QStringLiteral("stencils")};
        if (args.isSet(QStringLiteral("view")))
            studio->setView(std::max<qsizetype>(0, views.indexOf(args.value(QStringLiteral("view")))));
        if (args.isSet(QStringLiteral("palette"))) studio->setPalette(args.value(QStringLiteral("palette")).toInt());
        if (args.isSet(QStringLiteral("tones"))) studio->setTones(args.value(QStringLiteral("tones")).toInt());
        if (args.value(QStringLiteral("grid")) == QLatin1String("1")) studio->setGrid(true);
        if (args.value(QStringLiteral("whole")) == QLatin1String("1")) studio->setCutOut(false);
        if (args.isSet(QStringLiteral("open"))) studio->open(QUrl::fromLocalFile(args.value(QStringLiteral("open"))));
        else if (args.isSet(QStringLiteral("sample"))) studio->openSample();
    }
    return app.exec();
}
