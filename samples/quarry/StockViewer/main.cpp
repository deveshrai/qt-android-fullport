// Stock Viewer: a ticker's quote, chart, price history and company details, from Yahoo
// Finance and SEC EDGAR (no API key). A Qt Widgets port of the PeroxIDE sample.
//   StockViewer [TICKER]
#include "mainwindow.h"

#include <QApplication>
#include <QPalette>

int main(int argc, char *argv[])
{
#ifdef Q_OS_ANDROID
    QApplication::setAttribute(Qt::AA_DontUseNativeMenuBar);
#endif
    QApplication app(argc, argv);
    QApplication::setApplicationName(QStringLiteral("Stock Viewer"));
    QApplication::setStyle(QStringLiteral("Fusion"));
    // Light on every system.
    QPalette light;
    const QColor ink(0x11, 0x18, 0x27);
    light.setColor(QPalette::Window, QColor(0xf8, 0xfa, 0xfc));
    light.setColor(QPalette::WindowText, ink);
    light.setColor(QPalette::Base, Qt::white);
    light.setColor(QPalette::AlternateBase, QColor(0xf1, 0xf5, 0xf9));
    light.setColor(QPalette::Text, ink);
    light.setColor(QPalette::Button, QColor(0xf1, 0xf5, 0xf9));
    light.setColor(QPalette::ButtonText, ink);
    light.setColor(QPalette::Highlight, QColor(0x25, 0x63, 0xeb));
    light.setColor(QPalette::HighlightedText, Qt::white);
    light.setColor(QPalette::PlaceholderText, QColor(0x94, 0xa3, 0xb8));
    light.setColor(QPalette::Disabled, QPalette::ButtonText, QColor(0xa0, 0xa8, 0xb4));
    QApplication::setPalette(light);
    // Sizes relative to the app font, in its own unit (Android's is in pixels).
    const QFont base = QApplication::font();
    auto size = [base](qreal f) {
        return base.pointSizeF() > 0 ? QString::number(base.pointSizeF() * f, 'f', 1) + QStringLiteral("pt")
                                     : QString::number(qRound(base.pixelSize() * f)) + QStringLiteral("px");
    };
    app.setStyleSheet(QStringLiteral("QLabel#name { font-size: %1; font-weight: 700; } QLabel#price { font-size: %2; font-weight: 600; }"
                                     " QLabel#change { font-size: %3; font-weight: 600; } QLabel[muted=\"true\"] { color: #64748b; }"
                                     " QGroupBox { font-weight: 600; }")
                          .arg(size(1.4), size(2.2), size(1.2)));

    const QStringList args = QApplication::arguments();
    MainWindow window(args.size() > 1 ? args.at(1) : QStringLiteral("AAPL"));
    window.show();
    return app.exec();
}
