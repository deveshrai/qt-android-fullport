#include "dashboardpage.h"

#include "hub.h"
#include "tileview.h"

#include <QGridLayout>
#include <QPushButton>

#include <cmath>

using kit::em;

DashboardPage::DashboardPage(Hub *hub, QWidget *parent)
    : ScrollPage(0, parent), m_hub(hub), m_grid(new QGridLayout),
      m_none(kit::wrapped(tr("No tiles yet. Add one, or make one from a topic in the Explorer."), kit::colors().muted))
{
    auto head = new QHBoxLayout;
    head->addWidget(kit::label(tr("Dashboard"), Qt::white, 1.8, QFont::Bold), 1);
    auto add = new QPushButton(tr("Add a tile"));
    head->addWidget(add);
    column()->addLayout(head);
    m_grid->setSpacing(em());
    column()->addLayout(m_grid);
    column()->addWidget(m_none);
    connect(add, &QPushButton::clicked, this, [this] {
        emit edit(-1, {{QStringLiteral("kind"), QStringLiteral("value")}, {QStringLiteral("low"), 0.0}, {QStringLiteral("high"), 100.0},
                       {QStringLiteral("color"), QStringLiteral("#38bdf8")}, {QStringLiteral("above"), std::nan("")}, {QStringLiteral("below"), std::nan("")}});
    });
    connect(hub, &Hub::tilesChanged, this, &DashboardPage::refresh);
    connect(this, &ScrollPage::widthChanged, this, [this](int width) {
        m_columns = qMax(1, (width + em()) / em(16));
        place();
    });
    refresh();
}

void DashboardPage::place() { kit::place(m_grid, QList<QWidget *>(m_tiles.begin(), m_tiles.end()), m_columns); }

// The widgets stay and show the new readings; only their number may change.
void DashboardPage::refresh()
{
    const QVariantList tiles = m_hub->tiles();
    const bool same = m_tiles.size() == tiles.size();
    while (m_tiles.size() > tiles.size())
        m_tiles.takeLast()->deleteLater();
    while (m_tiles.size() < tiles.size()) {
        auto view = new TileView;
        const int index = int(m_tiles.size());
        connect(view, &TileView::edit, this, [this, view, index] { emit edit(index, view->tile()); });
        connect(view, &TileView::command, this, [this, index](const QVariant &value) { m_hub->command(index, value); });
        m_tiles << view;
    }
    for (int i = 0; i < tiles.size(); ++i)
        m_tiles.at(i)->setTile(tiles.at(i).toMap());
    m_none->setVisible(tiles.isEmpty());
    if (!same)
        place();
}
