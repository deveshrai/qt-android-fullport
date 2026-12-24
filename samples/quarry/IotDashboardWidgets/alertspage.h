// Alerts: readings past a tile's limits, newest first; active ones in red.
#pragma once

#include "kit.h"

class Hub;

class AlertsPage : public ScrollPage
{
    Q_OBJECT
public:
    explicit AlertsPage(Hub *hub, QWidget *parent = nullptr);

private:
    void refresh();
    Hub *m_hub;
    QVBoxLayout *m_list;
};
