// Type a ticker and see its quote, a chart over 1 month to 5 years, the price history, and the
// company as SEC EDGAR knows it, with links out.
#pragma once
#include <QMainWindow>
#include <QVariantMap>

class PriceChart;
class QComboBox;
class QGridLayout;
class QGroupBox;
class QLabel;
class QLineEdit;
class QPushButton;
class QTableWidget;
class StockData;

class MainWindow : public QMainWindow
{
    Q_OBJECT
public:
    explicit MainWindow(const QString &ticker, QWidget *parent = nullptr);

protected:
    void resizeEvent(QResizeEvent *) override;

private:
    void lookUp();
    void showData(const QVariantMap &data);
    void relayout();
    StockData *m_data;
    QString m_ticker;
    QLineEdit *m_search;
    QComboBox *m_range;
    QLabel *m_name, *m_sub, *m_price, *m_change, *m_status, *m_low, *m_high;
    QList<QLabel *> m_stats, m_company;
    PriceChart *m_chart;
    QTableWidget *m_history;
    QGroupBox *m_chartBox, *m_statsBox, *m_companyBox, *m_historyBox;
    QPushButton *m_yahoo, *m_sec, *m_report, *m_website;
    QVariantMap m_links;
    QGridLayout *m_grid;
    int m_columns = 0;
};
