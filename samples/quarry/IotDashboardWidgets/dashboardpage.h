// The tiles, in a grid whose columns follow the width (one column on a phone).
#pragma once

#include "kit.h"

#include <QVariantMap>

class Hub;
class TileView;

class DashboardPage : public ScrollPage
{
    Q_OBJECT
public:
    explicit DashboardPage(Hub *hub, QWidget *parent = nullptr);

signals:
    void edit(int index, const QVariantMap &tile); // index -1: a new one

private:
    void refresh();
    void place();
    Hub *m_hub;
    QGridLayout *m_grid;
    QLabel *m_none;
    QList<TileView *> m_tiles;
    int m_columns = 1;
};
