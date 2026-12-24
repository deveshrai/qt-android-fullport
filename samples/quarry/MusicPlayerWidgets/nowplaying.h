#ifndef NOWPLAYING_H
#define NOWPLAYING_H

#include <QWidget>

class ItemModel;
class Music;

namespace Ui {
class NowPlaying;
}

// The cover big, the title, the bar, the controls, and what's next beside them when there's
// room.
class NowPlaying : public QWidget
{
    Q_OBJECT

public:
    explicit NowPlaying(QWidget *parent = nullptr);
    ~NowPlaying() override;
    void setMusic(Music *music);
    void setCompact(bool compact);

signals:
    void closed();

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    void showNow();
    void showProgress();

    Ui::NowPlaying *ui;
    Music *m_music = nullptr;
    ItemModel *m_queue;
    QColor m_tint;
};
#endif // NOWPLAYING_H
