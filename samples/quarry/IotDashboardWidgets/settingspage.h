// The broker (or the demo home), and the dashboard as a file. The form is settings.ui.
#pragma once

#include "kit.h"
#include "ui_settings.h"

class Hub;

class SettingsPage : public ScrollPage
{
    Q_OBJECT
public:
    explicit SettingsPage(Hub *hub, QWidget *parent = nullptr);

private:
    void load();
    void apply();
    Hub *m_hub;
    Ui::SettingsForm m_form;
};
