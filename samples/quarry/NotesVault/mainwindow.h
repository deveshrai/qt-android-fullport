// The window: a navigation rail (a tab bar on a phone), the notes list, the note (edit,
// split or read), and the Tags and Settings pages.
#pragma once

#include "vault.h"

#include <QMainWindow>
#include <QTimer>

class QButtonGroup;
class QToolButton;

QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

    void showPage(const QString &page);       // notes, tags, settings
    bool openNamedNote(const QString &name);  // as a [[link]] would

protected:
    void resizeEvent(QResizeEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    void setUpNotes();
    void setUpTags();
    void setUpSettings();
    void updateFab();
    void applyLayout(bool narrow);
    void refreshList();
    void refreshTags();
    void refreshSettings();
    void openNote(const QString &path);
    void showNoteOnPhone(bool show);
    void saveNow();
    void render();
    void setMode(int mode);
    void onLink(const QUrl &url);
    void toggleTask(int line);
    void onChangedOnDisk(const QString &path);
    void toast(const QString &text);

    Ui::MainWindow *ui;
    Vault m_vault;
    QButtonGroup *m_nav = nullptr;   // the rail's pages
    QButtonGroup *m_modes = nullptr; // edit, split, read
    QToolButton *m_fab = nullptr;    // a phone's New note: the round button above the bar

    QString m_current;   // the open note's path
    QString m_saved;     // its text as last written or read
    QTimer m_saveTimer;  // saves a moment after typing stops
    int m_mode = 1;      // 0 edit, 1 split, 2 read
    int m_narrow = -1;
    bool m_loading = false;
};
