// Units, how often to refresh, and official alerts. The form is settings.ui.
#pragma once

#include "kit.h"
#include "ui_settings.h"

class Service;

class SettingsPage : public ScrollPage
{
    Q_OBJECT
public:
    explicit SettingsPage(Service *service, QWidget *parent = nullptr);

private:
    Ui::SettingsForm m_form;
};
