#pragma once

#include <QMainWindow>

QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

// The code-behind for mainwindow.ui (a port of PeroxIDE's word-counter sample).
class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

    static int countWords(const QString &text, bool skipNumbers);

private slots:
    void on_input_textChanged();
    void on_ignoreNumbers_toggled(bool);
    void on_clear_clicked();
    void on_about_clicked();

private:
    void update();
    Ui::MainWindow *ui;
};
