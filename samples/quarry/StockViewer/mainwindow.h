// Type a ticker and see its quote, a chart over 1 month to 5 years, the price history, and the
// company as SEC EDGAR knows it, with links out.
#pragma once
#include <QMainWindow>
#include <QVariantMap>

class StockData;

QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT
public:
    explicit MainWindow(const QString &ticker, QWidget *parent = nullptr);
    ~MainWindow() override;

protected:
    void resizeEvent(QResizeEvent *) override;

private:
    void lookUp();
    void showData(const QVariantMap &data);
    void relayout();
    Ui::MainWindow *ui;
    StockData *m_data;
    QString m_ticker;
    QVariantMap m_links;
    int m_columns = 0;
};
