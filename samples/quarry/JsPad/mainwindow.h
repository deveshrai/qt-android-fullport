// The window: the editor over the console, menus, a toolbar and the status bar.
#pragma once

#include <QMainWindow>
#include <QStringList>
#include <QThread>
#include <QTimer>

class JsRunner;
namespace Ui { class MainWindow; }

class MainWindow : public QMainWindow
{
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

    bool openFile(const QString &path);
    void openExample(const QString &name);
    void run();

signals:
    void runRequested(const QString &code);
    void evaluateRequested(const QString &line);

protected:
    void closeEvent(QCloseEvent *event) override;
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    bool maybeSave();
    bool save();
    bool saveAs();
    void setFile(const QString &path);
    void appendOutput(int kind, const QString &text);
    void setRunning(bool running);
    void updateStatus();

    Ui::MainWindow *ui;
    QString m_path;
    QThread m_thread;
    JsRunner *m_runner;
    QTimer m_watchdog;
    QStringList m_history;
    int m_historyPos = 0;
};
