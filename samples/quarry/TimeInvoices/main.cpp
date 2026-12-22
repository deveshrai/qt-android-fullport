// Time & Invoices: track time against clients' projects, turn it into invoices, send them as
// PDFs, and see what's unbilled, outstanding and paid. A Qt Widgets port of the PeroxIDE
// sample of the same name; the data is SQLite in the app's data folder.
#include "mainwindow.h"
#include "store.h"
#include "invoicepdf.h"

#include <QApplication>
#include <QMessageBox>
#include <QPalette>

int main(int argc, char *argv[])
{
#ifdef Q_OS_ANDROID
    // Android's native action bar would overlap the window; the app has no menus anyway.
    QApplication::setAttribute(Qt::AA_DontUseNativeMenuBar);
#endif
    QApplication app(argc, argv);
    QApplication::setApplicationName(QStringLiteral("Time & Invoices"));
    QApplication::setOrganizationName(QStringLiteral("Quarry"));

    // A light design on every system, whatever its dark mode says.
    QApplication::setStyle(QStringLiteral("Fusion"));
    QPalette light;
    const QColor ink(0x11, 0x18, 0x27);
    light.setColor(QPalette::Window, QColor(0xf9, 0xfa, 0xfb));
    light.setColor(QPalette::WindowText, ink);
    light.setColor(QPalette::Base, Qt::white);
    light.setColor(QPalette::AlternateBase, QColor(0xf3, 0xf4, 0xf6));
    light.setColor(QPalette::Text, ink);
    light.setColor(QPalette::Button, QColor(0xf3, 0xf4, 0xf6));
    light.setColor(QPalette::ButtonText, ink);
    light.setColor(QPalette::Highlight, QColor(0x4f, 0x46, 0xe5));
    light.setColor(QPalette::HighlightedText, Qt::white);
    light.setColor(QPalette::PlaceholderText, QColor(0x9c, 0xa3, 0xaf));
    light.setColor(QPalette::ToolTipBase, ink);
    light.setColor(QPalette::ToolTipText, Qt::white);
    light.setColor(QPalette::Disabled, QPalette::Text, QColor(0x6b, 0x72, 0x80));
    light.setColor(QPalette::Disabled, QPalette::ButtonText, QColor(0x9c, 0xa3, 0xaf));
    QApplication::setPalette(light);

    // Sizes relative to the app's font, in its own unit: Android's is set in pixels, so its
    // pointSizeF() is -1.
    const QFont base = QApplication::font();
    auto size = [base](qreal f) {
        return base.pointSizeF() > 0 ? QString::number(base.pointSizeF() * f, 'f', 1) + QStringLiteral("pt")
                                     : QString::number(qRound(base.pixelSize() * f)) + QStringLiteral("px");
    };
    app.setStyleSheet(QStringLiteral(R"(
        QWidget#side { background: #111827; }
        QLabel#brand { color: white; font-weight: 700; font-size: %1; padding: 4px 8px 12px 8px; }
        QListWidget#sidebar { background: transparent; color: #d1d5db; border: none; outline: none; }
        QListWidget#sidebar::item { padding-left: 8px; border-radius: 6px; }
        QListWidget#sidebar::item:selected { background: #1f2937; color: white; }
        QFrame#card { background: white; border: 1px solid #e5e7eb; border-radius: 10px; }
        QFrame#card QLabel { background: transparent; }
        QLabel#cardTitle { color: #6b7280; font-size: %2; font-weight: 700; }
        QLabel#statValue { font-size: %3; font-weight: 700; }
        QLabel#pageTitle { font-size: %4; font-weight: 700; }
        QLabel#timer { font-size: %3; font-weight: 600; }
        QLabel#muted { color: #6b7280; }
        QLabel#strong { font-weight: 600; }
        QPushButton { padding: 5px 12px; }
        QPushButton#primary { background: #4f46e5; color: white; border: none; border-radius: 6px; padding: 6px 14px; font-weight: 600; }
        QPushButton#primary:disabled { background: #a5b4fc; }
        QPushButton#primary[running="true"] { background: #dc2626; }
        QPushButton#danger { color: #dc2626; }
        QPushButton#flat { border: none; background: transparent; color: #4f46e5; font-weight: 600; padding: 2px 0; }
        QTabBar#bottomTabs { background: white; border-top: 1px solid #e5e7eb; }
        QTabBar#bottomTabs::tab { padding: 10px 2px; border: none; color: #6b7280; background: white; }
        QTabBar#bottomTabs::tab:selected { color: #4f46e5; font-weight: 700; border-top: 3px solid #4f46e5; }
        QTreeWidget, QTableWidget { border: 1px solid #e5e7eb; border-radius: 8px; }
        QFrame#card QTreeWidget { border: none; }
        QTreeWidget::item { padding: 3px 0; }
        QProgressBar { border: none; background: #e5e7eb; border-radius: 3px; }
        QProgressBar::chunk { background: #4f46e5; border-radius: 3px; }
    )")
                          .arg(size(1.25), size(0.75), size(1.6), size(1.45)));

    const QString error = Store::open();
    if (!error.isEmpty()) {
        QMessageBox::critical(nullptr, QObject::tr("Time & Invoices"), QObject::tr("Can't open the database: %1").arg(error));
        return 1;
    }
    // --save-pdf INV-2026-004 file.pdf: write that invoice as a PDF and quit.
    if (const int i = QApplication::arguments().indexOf(QStringLiteral("--save-pdf")); i > 0 && i + 2 < QApplication::arguments().size()) {
        for (const Invoice &inv : Store::invoices())
            if (inv.number == QApplication::arguments().at(i + 1))
                return InvoicePdf::save(inv.id, QApplication::arguments().at(i + 2)).isEmpty() ? 0 : 1;
        return 1;
    }
    MainWindow window;
    if (const int page = QApplication::arguments().indexOf(QStringLiteral("--page")); page > 0 && page + 1 < QApplication::arguments().size())
        window.showPage(QStringList{QStringLiteral("dashboard"), QStringLiteral("time"), QStringLiteral("invoices"), QStringLiteral("clients"),
                                    QStringLiteral("settings")}
                            .indexOf(QApplication::arguments().at(page + 1)));
    // --invoice INV-2026-004: open on that invoice.
    if (const int i = QApplication::arguments().indexOf(QStringLiteral("--invoice")); i > 0 && i + 1 < QApplication::arguments().size())
        for (const Invoice &inv : Store::invoices())
            if (inv.number == QApplication::arguments().at(i + 1))
                window.openInvoice(inv.id);
    window.show();
    return app.exec();
}
