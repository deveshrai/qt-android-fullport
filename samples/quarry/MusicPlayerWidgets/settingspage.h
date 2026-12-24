#ifndef SETTINGSPAGE_H
#define SETTINGSPAGE_H

#include <QScrollArea>

class Music;

namespace Ui {
class SettingsPage;
}

// Where the music is, the samples, and the downloaded episodes.
class SettingsPage : public QScrollArea
{
    Q_OBJECT

public:
    explicit SettingsPage(QWidget *parent = nullptr);
    ~SettingsPage() override;
    void setMusic(Music *music);
    void setCompact(bool compact);

private:
    void refresh();

    Ui::SettingsPage *ui;
    Music *m_music = nullptr;
};
#endif // SETTINGSPAGE_H
