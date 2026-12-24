#ifndef PODCASTSPAGE_H
#define PODCASTSPAGE_H

#include <QStackedWidget>

class ItemModel;
class Music;

namespace Ui {
class PodcastsPage;
}

// The shows followed, a field to follow another by its feed, and one show, opened over them,
// with its episodes.
class PodcastsPage : public QStackedWidget
{
    Q_OBJECT

public:
    explicit PodcastsPage(QWidget *parent = nullptr);
    ~PodcastsPage() override;
    void setMusic(Music *music);
    void setCompact(bool compact);

private:
    void refresh();
    void follow();

    Ui::PodcastsPage *ui;
    Music *m_music = nullptr;
    ItemModel *m_shows, *m_episodes;
};
#endif // PODCASTSPAGE_H
