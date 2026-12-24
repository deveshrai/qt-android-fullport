// Your name (it decides "Mine" and My work), the folder the boards live in (a synced one
// shares them), and exporting a board as Markdown. The form is settings.ui.
#pragma once

#include "kit.h"
#include "ui_settings.h"

class Store;

class SettingsPage : public ScrollPage
{
    Q_OBJECT
public:
    explicit SettingsPage(Store *store, QWidget *parent = nullptr);
    void setBoard(const QString &id);

signals:
    void toast(const QString &text);

private:
    Store *m_store;
    Ui::SettingsForm m_form;
    QString m_boardId;
};
