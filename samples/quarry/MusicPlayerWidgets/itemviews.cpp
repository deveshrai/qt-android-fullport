#include "itemviews.h"

#include "covers.h"
#include "kit.h"

#include <QIcon>
#include <QMouseEvent>
#include <QPainter>
#include <QStyle>
#include <QTextLayout>

using kit::em;

static QVariantMap itemAt(const QModelIndex &index) { return index.data(Qt::UserRole).toMap(); }
static QString text(const QVariantMap &item, const char *key) { return item.value(QLatin1String(key)).toString(); }

static void paintRow(QPainter *p, const QStyleOptionViewItem &option)
{
    p->setRenderHint(QPainter::Antialiasing);
    if (option.state & QStyle::State_MouseOver) {
        p->setPen(Qt::NoPen);
        p->setBrush(kit::colors().alternate);
        p->drawRoundedRect(option.rect, em(0.5), em(0.5));
    }
}

static void line(QPainter *p, const QRect &r, const QString &text, const QColor &color, const QFont &font, int align = Qt::AlignLeft)
{
    p->setFont(font);
    p->setPen(color);
    p->drawText(r, align | Qt::AlignVCenter | Qt::TextSingleLine, p->fontMetrics().elidedText(text, Qt::ElideRight, r.width()));
}

// Text over at most `most` lines, the last one shortened; draws it if there's a painter. Its height.
static int wrapped(QPainter *p, const QPoint &at, int width, const QString &text, const QFont &font, int most)
{
    QTextLayout layout(text, font);
    const QFontMetrics metrics(font);
    layout.beginLayout();
    int y = 0;
    for (int n = 0; n < most; ++n) {
        QTextLine line = layout.createLine();
        if (!line.isValid())
            break;
        line.setLineWidth(width);
        const bool last = n == most - 1;
        if (p)
            p->drawText(QRect(at.x(), at.y() + y, width, metrics.height()), Qt::AlignLeft | Qt::TextSingleLine,
                        last ? metrics.elidedText(text.mid(line.textStart()), Qt::ElideRight, width) : text.mid(line.textStart(), line.textLength()));
        y += metrics.height();
    }
    layout.endLayout();
    return y;
}

// --- ItemModel ---

QVariant ItemModel::data(const QModelIndex &index, int role) const
{
    const QVariant item = m_items.at(index.row());
    return role == Qt::UserRole ? item : role == Qt::DisplayRole ? item.toMap().value(QStringLiteral("title")) : QVariant();
}

void ItemModel::setItems(const QVariantList &items)
{
    if (items == m_items)
        return;
    if (items.size() == m_items.size()) { // the same rows, saying something else: the list stays where it is
        m_items = items;
        emit dataChanged(index(0), index(int(m_items.size()) - 1));
        return;
    }
    beginResetModel();
    m_items = items;
    endResetModel();
}

// --- LongList ---

LongList::LongList(QWidget *parent)
    : QListView(parent)
{
    setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
    setResizeMode(Adjust);
    setMouseTracking(true);
}

void LongList::setModel(QAbstractItemModel *model)
{
    QListView::setModel(model);
    connect(model, &QAbstractItemModel::modelReset, this, [this] { updateGeometry(); });
    connect(model, &QAbstractItemModel::dataChanged, this, [this] {
        scheduleDelayedItemsLayout(); // a row may have another height now
        updateGeometry();
    });
}

QSize LongList::sizeHint() const
{
    QStyleOptionViewItem option;
    initViewItemOption(&option);
    option.rect.setWidth(viewport()->width());
    int height = 0;
    for (int i = 0; model() && i < model()->rowCount(); ++i)
        height += itemDelegate()->sizeHint(option, model()->index(i, 0)).height() + 2 * spacing();
    return {em(16), height};
}

void LongList::resizeEvent(QResizeEvent *event)
{
    QListView::resizeEvent(event);
    if (event->size().width() != event->oldSize().width())
        updateGeometry(); // text wraps elsewhere
}

// --- TileView ---

TileView::TileView(QWidget *parent)
    : QListView(parent)
{
    setViewMode(IconMode);
    setMovement(Static);
    setResizeMode(Adjust);
    setUniformItemSizes(true);
    setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setMouseTracking(true);
    setVerticalScrollMode(ScrollPerPixel);
}

void TileView::fitColumns()
{
    // The view keeps room for its scroll bar, whether it shows or not.
    const int width = maximumViewportSize().width() - style()->pixelMetric(QStyle::PM_ScrollBarExtent, nullptr, this) - 2, columns = qMax(2, width / m_wish), side = width / columns;
    setGridSize({side, side + em(3.4)});
}

void TileView::resizeEvent(QResizeEvent *event)
{
    fitColumns();
    QListView::resizeEvent(event);
}

QSize TileDelegate::sizeHint(const QStyleOptionViewItem &option, const QModelIndex &) const
{
    const auto view = qobject_cast<const QListView *>(option.widget);
    return view ? view->gridSize() : QSize(em(11), em(14.4));
}

void TileDelegate::paint(QPainter *p, const QStyleOptionViewItem &option, const QModelIndex &index) const
{
    const QVariantMap item = itemAt(index);
    p->save();
    paintRow(p, option);
    const QRect r = option.rect.adjusted(em(0.4), em(0.4), -em(0.4), -em(0.2));
    Covers::paint(p, QRect(r.left(), r.top(), r.width(), r.width()), item);
    const int y = r.top() + r.width() + em(0.3);
    line(p, QRect(r.left(), y, r.width(), em(1.25)), text(item, "title"), kit::colors().ink, kit::font(1, QFont::DemiBold));
    const QString second = text(item, m_second);
    line(p, QRect(r.left(), y + em(1.25), r.width(), em(1.1)), second, second.endsWith(QLatin1String(" new")) ? kit::colors().accent : kit::colors().muted, kit::font(0.85));
    p->restore();
}

// --- TrackDelegate ---

QSize TrackDelegate::sizeHint(const QStyleOptionViewItem &, const QModelIndex &) const { return {em(10), em(m_cover ? 3.6 : 2.8)}; }

void TrackDelegate::paint(QPainter *p, const QStyleOptionViewItem &option, const QModelIndex &index) const
{
    const QVariantMap item = itemAt(index);
    const bool playing = item.value(QStringLiteral("playing")).toBool();
    p->save();
    paintRow(p, option);
    QRect r = option.rect.adjusted(em(0.6), 0, -em(0.8), 0);
    const QString length = text(item, "length");
    line(p, r, length, kit::colors().muted, kit::font(0.85), Qt::AlignRight);
    r.setRight(r.right() - QFontMetrics(kit::font(0.85)).horizontalAdvance(length) - em(0.6));
    const QColor ink = playing ? kit::colors().accent : kit::colors().ink;
    if (m_cover) {
        Covers::paint(p, QRect(r.left(), r.top() + (r.height() - em(2.6)) / 2, em(2.6), em(2.6)), item);
        r.setLeft(r.left() + em(3.5));
        const QString album = text(item, "album"), who = text(item, item.contains(QStringLiteral("artist")) ? "artist" : "subtitle");
        const int middle = r.center().y();
        line(p, QRect(r.left(), middle - em(1.2), r.width(), em(1.2)), text(item, "title"), ink, kit::font(1, QFont::DemiBold));
        line(p, QRect(r.left(), middle + em(0.05), r.width(), em(1.1)), who + (album.isEmpty() ? QString() : QStringLiteral(" · ") + album), kit::colors().muted, kit::font(0.85));
    } else {
        line(p, QRect(r.left(), r.top(), em(1.6), r.height()), playing ? QStringLiteral("♪") : text(item, "number"), playing ? ink : kit::colors().muted, kit::font(1), Qt::AlignHCenter);
        r.setLeft(r.left() + em(2.5));
        line(p, r, text(item, "title"), ink, kit::font(1, QFont::DemiBold));
    }
    p->restore();
}

// --- EpisodeDelegate ---

QRect EpisodeDelegate::side(const QRect &row) { return {row.right() - em(4.4), row.top() + em(0.7), em(3.8), row.height() - em(1.4)}; }

QSize EpisodeDelegate::sizeHint(const QStyleOptionViewItem &option, const QModelIndex &index) const
{
    const QVariantMap item = itemAt(index);
    const int width = qMax(em(6), option.rect.width() - em(5.9));
    const bool heard = item.value(QStringLiteral("heard")).toDouble() > 0 || item.value(QStringLiteral("played")).toBool();
    return {em(10), em(0.7) + em(1.1) + wrapped(nullptr, {}, width, text(item, "title"), kit::font(1.08, QFont::DemiBold), 3)
                        + wrapped(nullptr, {}, width, text(item, "summary"), kit::font(1), 2) + (heard ? em(1.1) : 0) + em(0.8)};
}

void EpisodeDelegate::paint(QPainter *p, const QStyleOptionViewItem &option, const QModelIndex &index) const
{
    const QVariantMap item = itemAt(index);
    const bool playing = item.value(QStringLiteral("playing")).toBool(), played = item.value(QStringLiteral("played")).toBool();
    const double heard = item.value(QStringLiteral("heard")).toDouble();
    const kit::Colors &c = kit::colors();
    p->save();
    paintRow(p, option);
    const int left = option.rect.left() + em(0.7), width = qMax(em(6), option.rect.width() - em(5.9));
    int y = option.rect.top() + em(0.7);
    line(p, QRect(left, y, width, em(1)), text(item, "meta"), c.muted, kit::font(0.75, QFont::DemiBold));
    y += em(1.1);
    p->setFont(kit::font(1.08, QFont::DemiBold));
    p->setPen(playing ? c.accent : played ? c.muted : c.ink);
    y += wrapped(p, {left, y}, width, (playing ? QStringLiteral("♪ ") : QString()) + text(item, "title"), p->font(), 3);
    p->setFont(kit::font(1));
    p->setPen(c.muted);
    y += wrapped(p, {left, y}, width, text(item, "summary"), p->font(), 2);
    if (played) {
        line(p, QRect(left, y, width, em(1.1)), tr("Played"), c.muted, kit::font(0.8));
    } else if (heard > 0) { // how far
        p->setPen(Qt::NoPen);
        p->setBrush(c.button);
        const QRectF bar(left, y + em(0.5), em(8), em() * 0.25);
        p->drawRoundedRect(bar, bar.height() / 2, bar.height() / 2);
        p->setBrush(c.accent);
        p->drawRoundedRect(QRectF(bar.left(), bar.top(), bar.width() * heard, bar.height()), bar.height() / 2, bar.height() / 2);
    }
    // Download it: how far that is, a tick when it's here. Under it: heard or not.
    const QRect actions = side(option.rect), upper(actions.left(), actions.top(), actions.width(), em(1.9)), lower(actions.left(), upper.bottom(), actions.width(), em(1.6));
    const int state = item.value(QStringLiteral("state")).toInt();
    if (state == 0)
        QIcon(QStringLiteral(":/icons/download.svg")).paint(p, upper.adjusted(0, em(0.3), 0, -em(0.3)));
    else
        line(p, upper, state == 2 ? QStringLiteral("✓") : QStringLiteral("%1%").arg(qRound(item.value(QStringLiteral("progress")).toDouble() * 100)), c.muted, kit::font(state == 2 ? 1 : 0.8), Qt::AlignHCenter);
    line(p, lower, played ? tr("Unmark") : tr("Mark"), c.muted, kit::font(0.78), Qt::AlignHCenter);
    p->restore();
}

bool EpisodeDelegate::editorEvent(QEvent *event, QAbstractItemModel *, const QStyleOptionViewItem &option, const QModelIndex &index)
{
    if (event->type() != QEvent::MouseButtonRelease)
        return false;
    const QPoint pos = static_cast<QMouseEvent *>(event)->position().toPoint();
    const QVariantMap item = itemAt(index);
    const int episode = item.value(QStringLiteral("index")).toInt();
    const QRect actions = side(option.rect);
    if (pos.x() < actions.left() - em(0.3))
        emit play(episode);
    else if (pos.y() > actions.top() + em(1.9))
        emit mark(episode);
    else if (item.value(QStringLiteral("state")).toInt() == 0)
        emit download(episode);
    return true;
}
