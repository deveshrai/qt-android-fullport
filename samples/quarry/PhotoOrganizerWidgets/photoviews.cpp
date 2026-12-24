#include "photoviews.h"

#include "kit.h"
#include "library.h"
#include "thumbs.h"

#include <QIcon>
#include <QMouseEvent>
#include <QPainter>
#include <QStyle>
#include <QTimer>

using kit::em;

static const QColor kBlue(0x25, 0x63, 0xeb);

// --- PhotoGrid ---

PhotoGrid::PhotoGrid(QWidget *parent)
    : QListView(parent)
    , m_hold(new QTimer(this))
{
    setVerticalScrollMode(ScrollPerPixel);
    setSelectionMode(NoSelection);
    setResizeMode(Adjust);
    setFocusPolicy(Qt::NoFocus);
    m_hold->setSingleShot(true);
    m_hold->setInterval(500);
    kit::fingerScroll(this);
    connect(m_hold, &QTimer::timeout, this, [this] {
        if (m_pressed < 0)
            return;
        if (!m_library->picking())
            m_library->startPicking();
        m_library->togglePicked(m_pressed);
        m_pressed = -1; // letting go does nothing more
    });
}

int PhotoGrid::gap() { return qMax(2, em(0.25)); }

void PhotoGrid::setLibrary(Library *library)
{
    m_library = library;
    setItemDelegate(new PhotoRowDelegate(this, library));
    setModel(library->rows());
    connect(library, &Library::pickedChanged, viewport(), qOverload<>(&QWidget::update));
    connect(library, &Library::revisionChanged, viewport(), qOverload<>(&QWidget::update));
    connect(Thumbs::instance(), &Thumbs::ready, viewport(), qOverload<>(&QWidget::update));
    fitColumns();
}

void PhotoGrid::setWide(bool wide)
{
    m_wide = wide;
    setVerticalScrollBarPolicy(wide ? Qt::ScrollBarAlwaysOn : Qt::ScrollBarAlwaysOff);
    fitColumns();
}

void PhotoGrid::fitColumns()
{
    if (!m_library)
        return;
    const int width = viewport()->width(), columns = m_wide ? qMax(3, (width + gap()) / (em(10) + gap())) : 3;
    const int cell = (width - (columns - 1) * gap()) / columns;
    m_library->setColumns(columns);
    if (cell != m_cell) {
        m_cell = cell;
        scheduleDelayedItemsLayout();
    }
}

void PhotoGrid::resizeEvent(QResizeEvent *event)
{
    QListView::resizeEvent(event);
    fitColumns();
}

int PhotoGrid::photoAt(const QPoint &pos) const
{
    const QModelIndex index = indexAt(pos);
    const QVariantList ids = index.data(PhotoRows::IdsRole).toList();
    const int column = pos.x() / (m_cell + gap());
    return index.isValid() && column < ids.size() && pos.x() - column * (m_cell + gap()) < m_cell ? ids.at(column).toInt() : -1;
}

void PhotoGrid::mousePressEvent(QMouseEvent *event)
{
    m_pressedAt = event->position().toPoint();
    m_pressed = event->button() == Qt::LeftButton ? photoAt(m_pressedAt) : -1;
    m_hold->start();
}

void PhotoGrid::mouseMoveEvent(QMouseEvent *event)
{
    if ((event->position().toPoint() - m_pressedAt).manhattanLength() > em(0.6)) {
        m_pressed = -1;
        m_hold->stop();
    }
}

void PhotoGrid::mouseReleaseEvent(QMouseEvent *event)
{
    m_hold->stop();
    const int id = photoAt(event->position().toPoint());
    if (id < 0 || id != std::exchange(m_pressed, -1))
        return;
    if (m_library->picking())
        m_library->togglePicked(id);
    else
        emit opened(id);
}

void PhotoGrid::mouseDoubleClickEvent(QMouseEvent *event) { mousePressEvent(event); }

// --- PhotoRowDelegate ---

QSize PhotoRowDelegate::sizeHint(const QStyleOptionViewItem &, const QModelIndex &index) const
{
    return {em(10), index.data(PhotoRows::HeaderRole).toBool() ? em(2.8) : m_grid->cellSide() + PhotoGrid::gap()};
}

void PhotoRowDelegate::paint(QPainter *p, const QStyleOptionViewItem &option, const QModelIndex &index) const
{
    p->save();
    p->setRenderHint(QPainter::Antialiasing);
    if (index.data(PhotoRows::HeaderRole).toBool()) {
        const QRect line = option.rect.adjusted(0, 0, 0, -em(0.4));
        const QString title = index.data(PhotoRows::TitleRole).toString();
        p->setFont(kit::font(1.05, QFont::Bold));
        p->setPen(kit::colors().ink);
        p->drawText(line, Qt::AlignLeft | Qt::AlignBottom, title);
        const int width = p->fontMetrics().horizontalAdvance(title);
        p->setFont(kit::font(0.8));
        p->setPen(kit::colors().muted);
        p->drawText(line.adjusted(width + em(0.5), 0, 0, 0), Qt::AlignLeft | Qt::AlignBottom, index.data(PhotoRows::NoteRole).toString());
        p->restore();
        return;
    }
    static const QIcon heart(QStringLiteral(":/icons/heart-full.svg")), check(QStringLiteral(":/icons/check-white.svg"));
    const int side = m_grid->cellSide();
    QRect cell(option.rect.left(), option.rect.top(), side, side);
    for (const QVariant &v : index.data(PhotoRows::IdsRole).toList()) {
        const int id = v.toInt();
        const bool picked = m_library->picking() && m_library->isPicked(id);
        if (picked)
            p->fillRect(cell, QColor(0xe5, 0xe7, 0xeb));
        const int in = picked ? em(0.4) : 0;
        Thumbs::paint(p, cell.adjusted(in, in, -in, -in), m_library->thumb(id), 4);
        if (m_library->isFavorite(id))
            heart.paint(p, QRect(cell.left() + em(0.35), cell.bottom() - em(1.25), em(0.9), em(0.9)));
        if (m_library->picking()) {
            const QRect mark(cell.right() - em(1.65), cell.top() + em(0.35), em(1.3), em(1.3));
            p->setPen(QPen(Qt::white, 2));
            p->setBrush(picked ? kBlue : QColor(0, 0, 0, 64));
            p->drawEllipse(mark);
            if (picked)
                check.paint(p, mark.adjusted(em(0.25), em(0.25), -em(0.25), -em(0.25)));
        }
        cell.translate(side + PhotoGrid::gap(), 0);
    }
    p->restore();
}

// --- ItemModel ---

QVariant ItemModel::data(const QModelIndex &index, int role) const
{
    const QVariant item = m_items.at(index.row());
    return role == Qt::UserRole ? item : role == Qt::DisplayRole ? item.toMap().value(QStringLiteral("name")) : QVariant();
}

void ItemModel::setItems(const QVariantList &items)
{
    if (items.size() == m_items.size()) { // the list stays where it is
        m_items = items;
        if (!items.isEmpty())
            emit dataChanged(index(0), index(int(m_items.size()) - 1));
        return;
    }
    beginResetModel();
    m_items = items;
    endResetModel();
}

// --- AlbumView ---

AlbumView::AlbumView(QWidget *parent)
    : QListView(parent)
{
    setViewMode(IconMode);
    setMovement(Static);
    setResizeMode(Adjust);
    setUniformItemSizes(true);
    setSelectionMode(NoSelection);
    setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setVerticalScrollMode(ScrollPerPixel);
    setItemDelegate(new AlbumDelegate(this));
    kit::fingerScroll(this);
    connect(Thumbs::instance(), &Thumbs::ready, viewport(), qOverload<>(&QWidget::update));
}

void AlbumView::setWide(bool wide)
{
    m_wide = wide;
    fitColumns();
}

void AlbumView::fitColumns()
{
    // The view keeps room for its scroll bar, whether it shows or not.
    const int width = maximumViewportSize().width() - style()->pixelMetric(QStyle::PM_ScrollBarExtent, nullptr, this) - 2, columns = m_wide ? qMax(2, width / em(12)) : 2, side = width / columns;
    setGridSize({side, side + em(2.4)});
}

void AlbumView::resizeEvent(QResizeEvent *event)
{
    fitColumns();
    QListView::resizeEvent(event);
}

QSize AlbumDelegate::sizeHint(const QStyleOptionViewItem &option, const QModelIndex &) const
{
    const auto view = qobject_cast<const QListView *>(option.widget);
    return view ? view->gridSize() : QSize(em(12), em(14.4));
}

void AlbumDelegate::paint(QPainter *p, const QStyleOptionViewItem &option, const QModelIndex &index) const
{
    const QVariantMap item = index.data(Qt::UserRole).toMap();
    const QString cover = item.value(QStringLiteral("cover")).toString();
    p->save();
    const QRect r = option.rect.adjusted(0, 0, -em(0.8), 0), picture(r.left(), r.top(), r.width(), r.width());
    Thumbs::paint(p, picture, cover, em(0.6));
    if (cover.isEmpty()) {
        p->setOpacity(0.4);
        QIcon(index.row() == 0 ? QStringLiteral(":/icons/heart.svg") : QStringLiteral(":/icons/book-image.svg"))
            .paint(p, QRect(picture.center().x() - em(), picture.center().y() - em(), em(2), em(2)));
        p->setOpacity(1);
    }
    p->setFont(kit::font(1, QFont::DemiBold));
    p->setPen(kit::colors().ink);
    p->drawText(QRect(r.left(), picture.bottom() + em(0.25), r.width(), em(1.2)), Qt::AlignLeft | Qt::AlignVCenter, p->fontMetrics().elidedText(index.data().toString(), Qt::ElideRight, r.width()));
    p->setFont(kit::font(0.8));
    p->setPen(kit::colors().muted);
    p->drawText(QRect(r.left(), picture.bottom() + em(1.4), r.width(), em()), Qt::AlignLeft | Qt::AlignVCenter, item.value(QStringLiteral("note")).toString());
    p->restore();
}

// --- CopyDelegate ---

QSize CopyDelegate::sizeHint(const QStyleOptionViewItem &, const QModelIndex &) const { return {em(12), em(4)}; }

void CopyDelegate::paint(QPainter *p, const QStyleOptionViewItem &option, const QModelIndex &index) const
{
    const QVariantMap item = index.data(Qt::UserRole).toMap();
    const bool original = item.value(QStringLiteral("original")).toBool(), keep = item.value(QStringLiteral("keep")).toBool();
    p->save();
    p->setRenderHint(QPainter::Antialiasing);
    if (original)
        p->fillRect(option.rect, QColor(0xf9, 0xfa, 0xfb));
    p->fillRect(QRect(option.rect.left(), option.rect.bottom(), option.rect.width(), 1), QColor(0xf3, 0xf4, 0xf6));
    QRect r = option.rect.adjusted(em(0.5), em(0.5), -em(0.8), -em(0.5));
    Thumbs::paint(p, QRect(r.left(), r.top(), em(3), em(3)), m_library->thumb(item.value(QStringLiteral("id")).toInt()), 4);
    r.setLeft(r.left() + em(3.7));
    // The Keep box.
    p->setFont(kit::font(1));
    const QString word = tr("Keep");
    const int width = p->fontMetrics().horizontalAdvance(word);
    p->setPen(kit::colors().ink);
    p->drawText(r, Qt::AlignRight | Qt::AlignVCenter, word);
    const QRect box(r.right() - width - em(1.6), r.center().y() - em(0.55), em(1.1), em(1.1));
    p->setPen(QPen(keep ? kBlue : QColor(0x9c, 0xa3, 0xaf), 2));
    p->setBrush(keep ? kBlue : QColor(Qt::white));
    p->drawRoundedRect(box, em(0.2), em(0.2));
    if (keep)
        QIcon(QStringLiteral(":/icons/check-white.svg")).paint(p, box.adjusted(2, 2, -2, -2));
    r.setRight(box.left() - em(0.6));
    p->setPen(kit::colors().ink);
    p->drawText(QRect(r.left(), r.center().y() - em(1.2), r.width(), em(1.2)), Qt::AlignLeft | Qt::AlignVCenter, p->fontMetrics().elidedText(item.value(QStringLiteral("file")).toString(), Qt::ElideMiddle, r.width()));
    p->setFont(kit::font(0.8));
    p->setPen(kit::colors().muted);
    p->drawText(QRect(r.left(), r.center().y() + em(0.1), r.width(), em()), Qt::AlignLeft | Qt::AlignVCenter, item.value(QStringLiteral("size")).toString() + (original ? tr(" · the original") : QString()));
    p->restore();
}
