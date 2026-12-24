// Warnings: official ones from NOAA's National Weather Service for US places, and everywhere,
// warnings worked out from the forecast.
#pragma once

#include "kit.h"

class Service;

class AlertsPage : public ScrollPage
{
    Q_OBJECT
public:
    explicit AlertsPage(Service *service, QWidget *parent = nullptr);

private:
    void load();    // the official ones
    void refresh(); // ours
    Service *m_service;
    QString m_loadedFor;
    QLabel *m_title, *m_officialTitle, *m_note;
    QVBoxLayout *m_official, *m_derived;
};
