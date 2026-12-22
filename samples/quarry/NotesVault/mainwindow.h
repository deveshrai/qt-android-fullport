// The window: a navigation rail (a tab bar on a phone), the notes list, the note (edit,
// split or read), and the Tags and Settings pages.
#pragma once

#include "vault.h"

#include <QMainWindow>
#include <QTimer>

class QBoxLayout;
class QButtonGroup;
class QComboBox;
class QFrame;
class QLabel;
class QLineEdit;
class QListWidget;
class QPlainTextEdit;
class QPushButton;
class QSplitter;
class QStackedWidget;
class QTextBrowser;
class QToolButton;

class MainWindow : public QMainWindow
{
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);

    void showPage(const QString &page);       // notes, tags, settings
    bool openNamedNote(const QString &name);  // as a [[link]] would

protected:
    void resizeEvent(QResizeEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    QWidget *buildNotesPage();
    QWidget *buildTagsPage();
    QWidget *buildSettingsPage();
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

    Vault m_vault;
    QBoxLayout *m_root = nullptr;
    QWidget *m_rail = nullptr;
    QBoxLayout *m_railLayout = nullptr;
    QButtonGroup *m_nav = nullptr;
    QToolButton *m_newButton = nullptr;
    class NavBar *m_navBar = nullptr;     // a phone's pages, along the bottom
    QToolButton *m_fab = nullptr;         // a phone's New note: the round button above the bar
    QToolButton *m_todayInline = nullptr; // a phone's Today: beside the search box
    void updateFab();
    QStackedWidget *m_pages = nullptr;

    QBoxLayout *m_notesLayout = nullptr;
    QWidget *m_listPane = nullptr;
    QLineEdit *m_search = nullptr;
    QComboBox *m_folder = nullptr;
    QListWidget *m_list = nullptr;
    QWidget *m_notePane = nullptr;
    QStackedWidget *m_noteStack = nullptr; // the note, or "pick a note"
    QToolButton *m_back = nullptr;
    QLineEdit *m_title = nullptr;
    QButtonGroup *m_modes = nullptr;
    QToolButton *m_splitButton = nullptr;
    QFrame *m_conflict = nullptr;
    QSplitter *m_body = nullptr;
    QPlainTextEdit *m_editor = nullptr;
    QTextBrowser *m_reader = nullptr;

    QListWidget *m_tags = nullptr;
    QLabel *m_vaultPath = nullptr;
    QPushButton *m_emptyTrash = nullptr;

    QString m_current;   // the open note's path
    QString m_saved;     // its text as last written or read
    QTimer m_saveTimer;  // saves a moment after typing stops
    int m_mode = 1;      // 0 edit, 1 split, 2 read
    int m_narrow = -1;
    bool m_loading = false;
};
