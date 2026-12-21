// The window: a sidebar and five pages (mainwindow.ui).
#pragma once

#include <QDate>
#include <QMainWindow>
#include <QTimer>

class QSqlQueryModel;
namespace Ui { class MainWindow; }

class MainWindow : public QMainWindow
{
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

private:
    void refresh();
    void refreshDashboard();
    void refreshTransactions();
    void refreshRecurring();
    void refreshReport();
    void editTransaction(int id);
    int selectedTransaction() const;
    int selectedRule() const;
    void toast(const QString &text);

    Ui::MainWindow *ui;
    QDate m_month;
    QSqlQueryModel *m_txModel = nullptr;
    QTimer m_deleteArm;
};
