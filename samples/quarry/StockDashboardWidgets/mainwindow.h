#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QVariantMap>

class StockData;
class WatchModel;

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

// The dashboard: a watchlist with live prices (a sidebar, or a strip on a phone), a search,
// the chart with its range, the day's numbers, the company and the history.
class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;
    void show(const QString &ticker);
    using QMainWindow::show;

protected:
    void resizeEvent(QResizeEvent *event) override;

private:
    void showData(const QVariantMap &data);
    void say(const QString &message);
    void arrange();

    Ui::MainWindow *ui;
    StockData *m_stocks;
    WatchModel *m_watch;
    QString m_ticker;
    QVariantMap m_links;
    bool m_wide = true;
};
#endif // MAINWINDOW_H
