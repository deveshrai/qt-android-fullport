// Nutrition: log meals in plain words and see what they add up to. A Qt Quick port of the
// PeroxIDE sample of the same name.   appNutrition [--page today|history|plan|foods|goals]
#include <QCommandLineParser>
#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQuickStyle>
#include <QTextStream>

#include "nutrition.h"

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    QGuiApplication::setApplicationName(QStringLiteral("Nutrition"));
    QGuiApplication::setOrganizationName(QStringLiteral("Quarry"));
    QQuickStyle::setStyle(QStringLiteral("Basic"));
    QCommandLineParser args;
    args.addOption({QStringLiteral("page"), QStringLiteral("Open on a page."), QStringLiteral("page")});
    args.addOption({QStringLiteral("understand"), QStringLiteral("Print what a meal is understood as, and quit."), QStringLiteral("text")});
    args.process(app);
    if (args.isSet(QStringLiteral("understand"))) {
        Nutrition n;
        const QVariantMap u = n.understand(args.value(QStringLiteral("understand")));
        QTextStream out(stdout);
        if (!u.value(QStringLiteral("recipe")).toString().isEmpty())
            out << "dish: " << u.value(QStringLiteral("recipe")).toString() << "\n";
        for (const QVariant &v : u.value(QStringLiteral("items")).toList()) {
            const QVariantMap it = v.toMap();
            out << it.value(QStringLiteral("amount")).toDouble() << " " << n.units().at(it.value(QStringLiteral("unit")).toInt()) << " "
                << it.value(QStringLiteral("name")).toString() << " = " << qRound(it.value(QStringLiteral("grams")).toDouble()) << " g, "
                << qRound(it.value(QStringLiteral("kcal")).toDouble()) << " kcal\n";
        }
        for (const QVariant &w : u.value(QStringLiteral("unknown")).toList())
            out << "not understood: " << w.toString() << "\n";
        return 0;
    }
    QQmlApplicationEngine engine;
    engine.setInitialProperties({{QStringLiteral("startPage"), args.value(QStringLiteral("page"))}});
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed, &app, [] { QCoreApplication::exit(1); }, Qt::QueuedConnection);
    engine.loadFromModule("Nutrition", "Main");
    return app.exec();
}
