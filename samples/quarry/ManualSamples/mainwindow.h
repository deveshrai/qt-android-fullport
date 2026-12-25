// The window: the topics in a list, and each topic's page, with its samples' code and a
// button to run each. Wide, the list sits beside the page; on a phone the list is a page
// of its own, and a topic opens over it with a back arrow.
#pragma once

#include "samples.h"

#include <QMainWindow>

#include <atomic>
#include <functional>
#include <memory>

class QStringListModel;

QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;
    void showTopic(int index);

protected:
    void resizeEvent(QResizeEvent *e) override;
    void closeEvent(QCloseEvent *e) override;

private:
    struct Action { QString label; std::function<void()> run; };
    QWidget *topicPage(const QString &title, const QString &intro, const QList<QPair<QString, QList<Action>>> &samples, QWidget *output);
    QWidget *card(const QString &anchor, const QList<Action> &actions);
    void layoutFor(bool wide);

    Ui::MainWindow *ui;
    Samples::Ui m_ui; // the widgets the samples work with
    Samples::Document m_document;
    std::shared_ptr<std::atomic<bool>> m_stop;
    QStringListModel *m_names = nullptr;
    bool m_wide = true, m_onPage = false;
};
