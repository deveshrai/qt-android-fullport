// Radar: the last two hours of precipitation (RainViewer) over a darkened OpenStreetMap map,
// animated, with a slider to scrub and buttons to zoom.
#pragma once

#include <QHash>
#include <QPixmap>
#include <QSet>
#include <QStringList>
#include <QWidget>

class QLabel;
class QPushButton;
class QSlider;
class QTimer;
class Service;

class RadarMap : public QWidget
{
    Q_OBJECT
public:
    explicit RadarMap(Service *service, QWidget *parent = nullptr);
    void setFrame(const QString &baseUrl); // of the radar's tiles; they cover the map
    void zoomBy(int step);
    void preload(const QStringList &baseUrls) { m_all = baseUrls; update(); }

protected:
    void paintEvent(QPaintEvent *event) override;
    void wheelEvent(QWheelEvent *event) override;

private:
    const QPixmap *tile(const QString &url); // null while it loads
    Service *m_service;
    QHash<QString, QPixmap> m_tiles;
    QSet<QString> m_loading;
    QString m_frame;
    QStringList m_all;
    int m_zoom = 6, m_wheel = 0;
};

class RadarPage : public QWidget
{
    Q_OBJECT
public:
    explicit RadarPage(Service *service, QWidget *parent = nullptr);

protected:
    void showEvent(QShowEvent *event) override;
    void hideEvent(QHideEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;

private:
    void load();
    void showFrame(int index);
    void play(bool on);
    struct Frame
    {
        qint64 time;
        QString url;
    };
    Service *m_service;
    QList<Frame> m_frames;
    RadarMap *m_map;
    QWidget *m_bar;
    QPushButton *m_play;
    QSlider *m_slider;
    QLabel *m_clock;
    QTimer *m_timer;
};
