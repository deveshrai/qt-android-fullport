// A tile's settings: kind, title, topic, command topic, JSON field, unit, range, color,
// limits. Remove and reorder are here too. The form is tile.ui.
#pragma once

#include "ui_tile.h"

#include <QDialog>
#include <QVariantMap>

class Hub;

class TileDialog : public QDialog
{
    Q_OBJECT
public:
    TileDialog(Hub *hub, int index, const QVariantMap &tile, QWidget *parent); // index -1: a new one

private:
    void save();
    Hub *m_hub;
    int m_index;
    Ui::TileForm m_form;
};
