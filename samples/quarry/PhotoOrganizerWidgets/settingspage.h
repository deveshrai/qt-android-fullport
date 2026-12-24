#ifndef SETTINGSPAGE_H
#define SETTINGSPAGE_H

#include <QScrollArea>

class Library;

namespace Ui {
class SettingsPage;
}

// The folders the library shows, looking again, importing; the thumbnails.
class SettingsPage : public QScrollArea
{
    Q_OBJECT

public:
    explicit SettingsPage(QWidget *parent = nullptr);
    ~SettingsPage() override;
    void setLibrary(Library *library);
    void setWide(bool wide);

private:
    void refresh();
    void showFolders();

    Ui::SettingsPage *ui;
    Library *m_library = nullptr;
};
#endif // SETTINGSPAGE_H
