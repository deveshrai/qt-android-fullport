#include "boardspage.h"

#include "store.h"
#include "ui_newboard.h"

#include <QAbstractButton>
#include <QDialog>
#include <QGridLayout>
#include <QMenu>
#include <QPainter>
#include <QPainterPath>
#include <QPushButton>

using kit::em;

namespace {

class BoardTile : public QAbstractButton
{
public:
    explicit BoardTile(const QVariantMap &board)
        : m_color(board.value(QStringLiteral("color")).toString()), m_summary(board.value(QStringLiteral("summary")).toString())
    {
        setText(board.value(QStringLiteral("name")).toString());
        setCursor(Qt::PointingHandCursor);
        setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
        setAttribute(Qt::WA_Hover);
    }
    QSize sizeHint() const override { return {em(14), em(6)}; }

protected:
    void paintEvent(QPaintEvent *) override
    {
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        const kit::Colors &c = kit::colors();
        QPainterPath box;
        box.addRoundedRect(QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5), em(0.6), em(0.6));
        p.fillPath(box, underMouse() || hasFocus() ? c.alternate : c.base);
        p.setClipPath(box);
        p.fillRect(0, 0, width(), em(0.4), m_color);
        p.setClipping(false);
        p.setPen(c.line);
        p.drawPath(box);
        QRect r = rect().adjusted(em(), em(1.1), -em(), -em(0.5));
        p.setPen(c.ink);
        p.setFont(kit::font(1.15, QFont::Bold));
        p.drawText(r, Qt::AlignLeft | Qt::AlignTop, p.fontMetrics().elidedText(text(), Qt::ElideRight, r.width()));
        r.setTop(r.top() + p.fontMetrics().height() + em(0.3));
        p.setPen(c.muted);
        p.setFont(kit::font(1));
        p.drawText(r, Qt::AlignLeft | Qt::AlignTop | Qt::TextWordWrap, m_summary);
    }

private:
    QColor m_color;
    QString m_summary;
};

} // namespace

BoardsPage::BoardsPage(Store *store, QWidget *parent)
    : ScrollPage(0, parent), m_store(store), m_grid(new QGridLayout), m_none(kit::wrapped(tr("No boards yet. Make one with + New board."), kit::colors().muted))
{
    auto head = new QHBoxLayout;
    head->addWidget(kit::label(tr("Boards"), {}, 1.6, QFont::Bold), 1);
    auto add = new QPushButton(tr("+ New board"));
    head->addWidget(add);
    column()->addLayout(head);
    m_grid->setSpacing(em());
    column()->addLayout(m_grid);
    column()->addWidget(m_none);
    connect(add, &QPushButton::clicked, this, &BoardsPage::newBoard);
    connect(store, &Store::changed, this, &BoardsPage::refresh);
    connect(this, &ScrollPage::widthChanged, this, [this](int width) {
        m_columns = qMax(1, width / em(16));
        place();
    });
    refresh();
}

void BoardsPage::place() { kit::place(m_grid, m_tiles, m_columns); }

void BoardsPage::refresh()
{
    for (QWidget *tile : std::as_const(m_tiles))
        tile->deleteLater();
    m_tiles.clear();
    for (const QVariant &v : m_store->boards()) {
        const QVariantMap board = v.toMap();
        const QString id = board.value(QStringLiteral("id")).toString();
        auto tile = new BoardTile(board);
        connect(tile, &QAbstractButton::clicked, this, [this, id] { emit open(id); });
        tile->setContextMenuPolicy(Qt::CustomContextMenu); // a right click, or holding a finger on it
        connect(tile, &QWidget::customContextMenuRequested, this, [this, tile, id](const QPoint &pos) {
            auto menu = new QMenu(this);
            menu->setAttribute(Qt::WA_DeleteOnClose);
            menu->addAction(tr("Delete the board"), m_store, [this, id] { m_store->deleteBoard(id); });
            menu->popup(tile->mapToGlobal(pos));
        });
        m_tiles << tile;
    }
    m_none->setVisible(m_tiles.isEmpty());
    place();
}

void BoardsPage::newBoard()
{
    auto dialog = new QDialog(window());
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    Ui::NewBoardDialog form;
    form.setupUi(dialog);
    form.name->setFocus();
    connect(dialog, &QDialog::accepted, this, [this, form] { emit open(m_store->newBoard(form.name->text(), form.start->currentIndex())); });
    dialog->open();
}
