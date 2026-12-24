#ifndef MINIPLAYER_H
#define MINIPLAYER_H

#include <QWidget>

class Music;

namespace Ui {
class MiniPlayer;
}

// What's playing, under every page: tap it for Now Playing. Wide, it has every control; on a
// phone, play and next, with the progress as a line along its top.
class MiniPlayer : public QWidget
{
    Q_OBJECT

public:
    explicit MiniPlayer(QWidget *parent = nullptr);
    ~MiniPlayer() override;
    void setMusic(Music *music);
    void setCompact(bool compact);

signals:
    void opened();

protected:
    void paintEvent(QPaintEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;

private:
    void showNow();
    void showProgress();
    void placeBars();

    Ui::MiniPlayer *ui;
    Music *m_music = nullptr;
    bool m_compact = false;
    double m_through = 0;
};
#endif // MINIPLAYER_H
