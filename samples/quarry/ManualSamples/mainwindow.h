// The window: the topics in a list, and each topic's page, with its samples' code and a
// button to run each. Wide, the list sits beside the page; on a phone the list is a page
// of its own, and a topic opens over it with a back arrow.
#pragma once

#include "samples.h"

#include <QMainWindow>

#include <atomic>
#include <functional>
#include <memory>

class QListWidget;
class QStackedWidget;
class QStringListModel;
class QToolButton;
class QVBoxLayout;

class MainWindow : public QMainWindow
{
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);
    void showTopic(int index);

protected:
    void resizeEvent(QResizeEvent *e) override;
    void closeEvent(QCloseEvent *e) override;

private:
    struct Action { QString label; std::function<void()> run; };
    QWidget *topicPage(const QString &title, const QString &intro, const QList<QPair<QString, QList<Action>>> &samples, QWidget *output);
    QWidget *card(const QString &anchor, const QList<Action> &actions);
    void layoutFor(bool wide);

    Samples::Ui m_ui;
    Samples::Document m_document;
    std::shared_ptr<std::atomic<bool>> m_stop;
    QStringListModel *m_names = nullptr;
    QListWidget *m_topics = nullptr;
    QStackedWidget *m_pages = nullptr, *m_root = nullptr;
    QWidget *m_listPane = nullptr, *m_pagePane = nullptr, *m_split = nullptr;
    QToolButton *m_back = nullptr;
    bool m_wide = true, m_onPage = false;
};
