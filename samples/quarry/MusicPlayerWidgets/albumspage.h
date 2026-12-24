#ifndef ALBUMSPAGE_H
#define ALBUMSPAGE_H

#include <QStackedWidget>

class ItemModel;
class Music;

namespace Ui {
class AlbumsPage;
}

// Albums as columns of covers; one album, opened over them, with its songs.
class AlbumsPage : public QStackedWidget
{
    Q_OBJECT

public:
    explicit AlbumsPage(QWidget *parent = nullptr);
    ~AlbumsPage() override;
    void setMusic(Music *music);
    void setCompact(bool compact); // on a phone

private:
    void refresh();

    Ui::AlbumsPage *ui;
    Music *m_music = nullptr;
    ItemModel *m_albums, *m_tracks;
};
#endif // ALBUMSPAGE_H
