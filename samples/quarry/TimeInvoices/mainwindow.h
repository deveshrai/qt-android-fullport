// The window: a dark sidebar on a wide screen, a tab bar along the bottom on a phone, and the
// five pages. Any page that writes says so, and the others refresh.
#pragma once
#include <QMainWindow>

QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;
    void showPage(int index);
    void openInvoice(qint64 id);

protected:
    void resizeEvent(QResizeEvent *) override;

private:
    void refreshAll();
    Ui::MainWindow *ui;
};
