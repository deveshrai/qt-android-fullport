// Expense Tracker: personal finance by month (dashboard, transactions, recurring payments,
// reports) on SQLite. A Qt Widgets port of the PeroxIDE sample of the same name.
#include "mainwindow.h"
#include "store.h"

#include <QAbstractItemView>
#include <QApplication>
#include <QScroller>
#include <QMessageBox>
#include <QPalette>
#include <QStyle>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QApplication::setApplicationName(QStringLiteral("Expense Tracker"));
    QApplication::setOrganizationName(QStringLiteral("Quarry"));
    // A light design on every system, whatever the system's dark mode says.
    QApplication::setStyle(QStringLiteral("Fusion"));
    QPalette light;
    light.setColor(QPalette::Window, QColor(0xf8, 0xfa, 0xfc));
    light.setColor(QPalette::WindowText, QColor(0x0f, 0x17, 0x2a));
    light.setColor(QPalette::Base, Qt::white);
    light.setColor(QPalette::AlternateBase, QColor(0xf1, 0xf5, 0xf9));
    light.setColor(QPalette::Text, QColor(0x0f, 0x17, 0x2a));
    light.setColor(QPalette::Button, QColor(0xe2, 0xe8, 0xf0));
    light.setColor(QPalette::ButtonText, QColor(0x0f, 0x17, 0x2a));
    light.setColor(QPalette::Highlight, QColor(0x4f, 0x46, 0xe5));
    light.setColor(QPalette::HighlightedText, Qt::white);
    light.setColor(QPalette::PlaceholderText, QColor(0x94, 0xa3, 0xb8));
    QApplication::setPalette(light);

    const QString error = Store::open();
    if (!error.isEmpty()) {
        QMessageBox::critical(nullptr, QObject::tr("Expense Tracker"),
                              QObject::tr("Can't open the database: %1").arg(error));
        return 1;
    }
    Store::postDueRules(QDate::currentDate()); // rent, pay and subscriptions due by today

    MainWindow window;
    window.show();
#ifdef Q_OS_ANDROID
    // Touch screens: Qt Widgets doesn't scroll with a finger by itself. Let a drag scroll
    // (and flick) every scrolling view; taps still select and click.
    for (QAbstractScrollArea *area : window.findChildren<QAbstractScrollArea *>()) {
        QScroller::grabGesture(area->viewport(), QScroller::LeftMouseButtonGesture);
        if (auto view = qobject_cast<QAbstractItemView *>(area)) {
            view->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
            view->setHorizontalScrollMode(QAbstractItemView::ScrollPerPixel);
        }
    }
#endif
    return app.exec();
}
