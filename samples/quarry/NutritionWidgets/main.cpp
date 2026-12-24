// Nutrition: log meals in plain words and see what they add up to. The Qt Widgets twin of the
// Qt Quick sample of the same name.
//   NutritionWidgets [--page today|history|plan|foods|goals] [--meal "spag bol"] [--understand "spag bol"]
#include "mainwindow.h"

#include "kit.h"
#include "nutrition.h"

#include <QApplication>
#include <QCommandLineParser>
#include <QIcon>
#include <QTextStream>

static void setLook()
{
    kit::Colors c;
    c.window = QColor(0xf4, 0xf8, 0xf5);
    c.ink = QColor(0x1f, 0x2d, 0x27);
    c.base = Qt::white;
    c.alternate = QColor(0xee, 0xf4, 0xf0);
    c.button = QColor(0xe8, 0xf0, 0xeb);
    c.accent = QColor(0x15, 0x80, 0x3d);
    c.onAccent = Qt::white;
    c.muted = QColor(0x6b, 0x7c, 0x73);
    c.line = QColor(0xd3, 0xde, 0xd7);
    kit::setup(c);
}

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    QApplication::setApplicationName(QStringLiteral("Nutrition Widgets"));
    QApplication::setOrganizationName(QStringLiteral("Quarry"));
    QApplication::setWindowIcon(QIcon(QStringLiteral(":/icons/app-icon.svg")));
    setLook();

    QCommandLineParser args;
    args.addHelpOption();
    args.addOption({QStringLiteral("page"), QStringLiteral("Open on a page."), QStringLiteral("page")});
    args.addOption({QStringLiteral("meal"), QStringLiteral("Start with this meal written."), QStringLiteral("text")});
    args.addOption({QStringLiteral("understand"), QStringLiteral("Print what a meal is understood as, and quit."), QStringLiteral("text")});
    args.process(a);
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

    Nutrition nutrition;
    MainWindow w(&nutrition);
    const QStringList pages{QStringLiteral("today"), QStringLiteral("history"), QStringLiteral("plan"), QStringLiteral("foods"), QStringLiteral("goals")};
    w.showPage(qMax(0, int(pages.indexOf(args.value(QStringLiteral("page")).toLower()))));
    if (args.isSet(QStringLiteral("meal")))
        w.writeMeal(args.value(QStringLiteral("meal")));
    w.show();
    return QApplication::exec();
}
