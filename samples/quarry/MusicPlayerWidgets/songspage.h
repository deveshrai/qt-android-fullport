#ifndef SONGSPAGE_H
#define SONGSPAGE_H

#include <QWidget>

class ItemModel;
class Music;

namespace Ui {
class SongsPage;
}

// Every song in one list, searched by title, artist or album.
class SongsPage : public QWidget
{
    Q_OBJECT

public:
    explicit SongsPage(QWidget *parent = nullptr);
    ~SongsPage() override;
    void setMusic(Music *music);
    void setCompact(bool compact);

private:
    void refresh();

    Ui::SongsPage *ui;
    Music *m_music = nullptr;
    ItemModel *m_songs;
};
#endif // SONGSPAGE_H
