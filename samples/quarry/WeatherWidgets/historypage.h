// History: today's high and low against the same date in each of the last 20 years, the
// records, and the last 30 days against the usual for each date (Open-Meteo's archive).
#pragma once

#include "kit.h"

#include <QDate>
#include <QHash>

class GlassCard;
class Service;
class Sparkline;
class YearsView;

class HistoryPage : public ScrollPage
{
    Q_OBJECT
public:
    explicit HistoryPage(Service *service, QWidget *parent = nullptr);

protected:
    void showEvent(QShowEvent *event) override;

private:
    void load();
    void refresh();
    struct Day
    {
        QDate date;
        double hi, lo;
    };
    Service *m_service;
    QString m_loadedFor;
    QList<Day> m_days;
    QLabel *m_title, *m_note, *m_records;
    GlassCard *m_yearsPanel, *m_monthPanel;
    YearsView *m_years;
    Sparkline *m_month;
};
