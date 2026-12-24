// Now and next: temperature, sky and range; a sentence about what's coming; the next 24
// hours; the week; and the details. The sky behind it follows the weather.
#pragma once

#include "kit.h"

class HoursView;
class Service;
class Sparkline;
class WeekView;

class OverviewPage : public QWidget
{
    Q_OBJECT
public:
    explicit OverviewPage(Service *service, QWidget *parent = nullptr);

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    void refresh();
    struct Tile
    {
        QLabel *big, *small;
    };
    Service *m_service;
    ScrollPage *m_page;
    QLabel *m_wait, *m_icon, *m_temp, *m_feels, *m_range, *m_summary, *m_age;
    ElideLabel *m_name, *m_region, *m_sky;
    Sparkline *m_line;
    HoursView *m_hours;
    WeekView *m_week;
    QBoxLayout *m_halves;
    QList<Tile> m_tiles;
    std::pair<QColor, QColor> m_colors;
};
