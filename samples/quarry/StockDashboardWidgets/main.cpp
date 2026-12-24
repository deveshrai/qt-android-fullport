// Stock Dashboard: a watchlist of live prices, a filled chart, the day's numbers, the company
// and the history. The Qt Widgets twin of the Qt Quick sample of the same name.
//   StockDashboardWidgets [TICKER]
#include "mainwindow.h"

#include "kit.h"

#include <QApplication>
#include <QIcon>

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    QApplication::setApplicationName(QStringLiteral("Stock Dashboard Widgets"));
    QApplication::setOrganizationName(QStringLiteral("Quarry"));
    QApplication::setWindowIcon(QIcon(QStringLiteral(":/icons/app-icon.svg")));

    kit::Colors c;
    c.dark = true;
    c.window = QColor(0x0e, 0x12, 0x1a);
    c.ink = QColor(0xe2, 0xe8, 0xf0);
    c.base = QColor(0x16, 0x1b, 0x26);
    c.alternate = QColor(0x18, 0x1e, 0x2b);
    c.button = QColor(0x1e, 0x26, 0x35);
    c.accent = QColor(0x3b, 0x82, 0xf6);
    c.onAccent = Qt::white;
    c.muted = QColor(0x85, 0x93, 0xa9);
    c.line = QColor(0x2b, 0x34, 0x45);
    kit::setup(c, QStringLiteral(R"(
QFrame#sidebar { background: #121722; }
QListView, QTableWidget { background: transparent; border: none; }
QHeaderView, QHeaderView::section { background: transparent; color: #8593a9; border: none; padding: %1px; }
QTableWidget::item { padding: %1px; border: none; }
)").arg(kit::em(0.25)));

    MainWindow w;
    w.show(argc > 1 ? QApplication::arguments().at(1) : QStringLiteral("AAPL"));
    w.show();
    return QApplication::exec();
}
