#include "preview.h"

#include "kit.h"
#include "studio.h"

#include <QPainter>
#include <QStandardItemModel>
#include <QStyledItemDelegate>

using kit::em;

// --- PictureView ---

PictureView::PictureView(QWidget *parent)
    : QWidget(parent)
{
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
}

void PictureView::setStudio(Studio *studio)
{
    m_studio = studio;
    connect(studio, &Studio::previewChanged, this, [this] {
        m_picture = {};
        update();
    });
    connect(studio, &Studio::settingsChanged, this, qOverload<>(&QWidget::update)); // another view, perhaps
}

void PictureView::resizeEvent(QResizeEvent *) { m_picture = {}; }

void PictureView::paintEvent(QPaintEvent *)
{
    static const char *const kinds[] = {"original", "subject", "pop"};
    if (!m_studio || !m_studio->hasPicture() || m_studio->view() > 2)
        return;
    const int margin = em(1.2);
    const QRect room = rect().adjusted(margin, margin, -margin, -margin);
    const qreal ratio = devicePixelRatioF();
    if (m_picture.isNull() || m_view != m_studio->view()) {
        m_view = m_studio->view();
        const QImage image = m_studio->render(QLatin1String(kinds[m_studio->view()]), (QSizeF(room.size()) * ratio).toSize());
        if (image.isNull())
            return;
        m_picture = QPixmap::fromImage(image);
        m_picture.setDevicePixelRatio(ratio);
    }
    QRectF at(QPointF(), QSizeF(m_picture.size()).scaled(room.size(), Qt::KeepAspectRatio));
    at.moveCenter(QRectF(room).center());
    QPainter p(this);
    p.setRenderHint(QPainter::SmoothPixmapTransform);
    p.drawPixmap(at, m_picture, QRectF(m_picture.rect()));
}

// --- StencilView ---

namespace {

enum { NoteRole = Qt::UserRole, PaintRole };

class SheetDelegate : public QStyledItemDelegate
{
public:
    explicit SheetDelegate(StencilView *view) : QStyledItemDelegate(view), m_view(view) {}
    QSize sizeHint(const QStyleOptionViewItem &, const QModelIndex &) const override { return m_view->cardSize(); }
    void paint(QPainter *p, const QStyleOptionViewItem &option, const QModelIndex &index) const override
    {
        p->save();
        p->setRenderHints(QPainter::Antialiasing | QPainter::SmoothPixmapTransform);
        const QRect card = option.rect.adjusted(0, 0, -em(0.8), 0);
        p->setPen(QColor(0x26, 0x25, 0x2c));
        p->setBrush(QColor(0x16, 0x15, 0x1b));
        p->drawRoundedRect(QRectF(card).adjusted(0.5, 0.5, -0.5, -0.5), em(0.9), em(0.9));
        const QRect room = card.adjusted(em(0.7), em(0.7), -em(0.7), -em(3.6));
        const QPixmap sheet = m_view->sheet(index.row(), room.size());
        QRectF at(QPointF(), QSizeF(sheet.size()).scaled(room.size(), Qt::KeepAspectRatio));
        at.moveCenter(QRectF(room).center());
        p->drawPixmap(at, sheet, QRectF(sheet.rect()));
        // The paint, which layer it is, and what to spray.
        QRect line(card.left() + em(0.8), card.bottom() - em(3.1), card.width() - em(1.6), em(2.6));
        p->setPen(QColor(0x55, 0x54, 0x5c));
        p->setBrush(index.data(PaintRole).value<QColor>());
        p->drawEllipse(QRect(line.left(), line.center().y() - em(0.6), em(1.2), em(1.2)));
        line.setLeft(line.left() + em(1.8));
        p->setPen(kit::colors().ink);
        p->setFont(kit::font(1, QFont::Bold));
        p->drawText(line, Qt::AlignLeft | Qt::AlignTop, p->fontMetrics().elidedText(index.data().toString(), Qt::ElideRight, line.width()));
        p->setPen(kit::colors().muted);
        p->setFont(kit::font(0.85));
        p->drawText(line, Qt::AlignLeft | Qt::AlignBottom, p->fontMetrics().elidedText(index.data(NoteRole).toString(), Qt::ElideRight, line.width()));
        p->restore();
    }

private:
    StencilView *m_view;
};

} // namespace

StencilView::StencilView(QWidget *parent)
    : QListView(parent)
    , m_layers(new QStandardItemModel(this))
{
    setFlow(LeftToRight);
    setSelectionMode(NoSelection);
    setHorizontalScrollMode(ScrollPerPixel);
    setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOn);
    setModel(m_layers);
    setItemDelegate(new SheetDelegate(this));
    kit::fingerScroll(this);
}

void StencilView::setStudio(Studio *studio)
{
    m_studio = studio;
    connect(studio, &Studio::madeChanged, this, &StencilView::refresh);
}

void StencilView::refresh()
{
    m_sheets.clear();
    const QVariantList layers = m_studio->layers();
    m_layers->setRowCount(int(layers.size()));
    for (int i = 0; i < layers.size(); ++i) {
        const QVariantMap layer = layers.at(i).toMap();
        const QModelIndex index = m_layers->index(i, 0);
        if (!m_layers->item(i))
            m_layers->setItem(i, new QStandardItem);
        m_layers->setData(index.isValid() ? index : m_layers->index(i, 0), layer.value(QStringLiteral("heading")), Qt::DisplayRole);
        m_layers->setData(m_layers->index(i, 0), layer.value(QStringLiteral("note")), NoteRole);
        m_layers->setData(m_layers->index(i, 0), layer.value(QStringLiteral("paint")), PaintRole);
    }
    scheduleDelayedItemsLayout();
    viewport()->update();
}

QSize StencilView::cardSize() const
{
    const int height = viewport()->height(), sheet = height - em(4.3);
    const double aspect = m_studio ? m_studio->stencilAspect() : 1;
    return {qMin(viewport()->width(), qMax(em(11), qRound(sheet * aspect) + em(2.2))), height};
}

QPixmap StencilView::sheet(int layer, const QSize &size)
{
    QPixmap &sheet = m_sheets[layer];
    if (sheet.isNull())
        sheet = QPixmap::fromImage(m_studio->render(QStringLiteral("stencil/%1").arg(layer), (QSizeF(size) * devicePixelRatioF()).toSize()));
    return sheet;
}

void StencilView::resizeEvent(QResizeEvent *event)
{
    QListView::resizeEvent(event);
    m_sheets.clear();
    scheduleDelayedItemsLayout();
}

// --- PaletteButton ---

PaletteButton::PaletteButton(QWidget *parent)
    : QAbstractButton(parent)
{
    setCheckable(true);
    setAutoExclusive(true);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
}

void PaletteButton::setColors(const Pop::Palette &palette)
{
    m_colors = palette;
    setText(QString::fromLatin1(palette.name));
    update();
}

QSize PaletteButton::sizeHint() const { return {em(5), em(5)}; }

void PaletteButton::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    const kit::Colors &c = kit::colors();
    const qreal border = isChecked() || hasFocus() ? 2 : 1;
    p.setPen(QPen(isChecked() ? c.accent : hasFocus() ? c.muted : c.line, border));
    p.setBrush(isDown() ? c.button : c.alternate);
    p.drawRoundedRect(QRectF(rect()).adjusted(border / 2, border / 2, -border / 2, -border / 2), em(0.7), em(0.7));
    const QRectF tile(em(0.5), em(0.5), width() - em(1), height() - em(2.2));
    p.setPen(Qt::NoPen);
    p.setBrush(QColor(m_colors.background));
    p.drawRoundedRect(tile, em(0.4), em(0.4));
    const double gap = em(0.2), pill = (tile.width() - em(0.5) - 4 * gap) / 5;
    for (int i = 0; i < 5; ++i) {
        p.setBrush(QColor(m_colors.tones[i]));
        p.drawRoundedRect(QRectF(tile.left() + em(0.25) + i * (pill + gap), tile.top() + em(0.25), pill, tile.height() - em(0.5)), pill / 2, pill / 2);
    }
    p.setFont(kit::font(0.95, isChecked() ? QFont::DemiBold : QFont::Normal));
    p.setPen(c.ink);
    p.drawText(QRectF(0, tile.bottom(), width(), height() - tile.bottom()), Qt::AlignCenter, text());
}

// --- BusyCover ---

BusyCover::BusyCover(QWidget *parent)
    : QWidget(parent)
{
    hide();
}

void BusyCover::show(const QString &text, bool overPicture)
{
    m_text = text;
    m_overPicture = overPicture;
    if (text.isEmpty()) {
        hide();
        return;
    }
    if (!m_timer)
        m_timer = startTimer(16);
    QWidget::show();
    raise();
    update();
}

void BusyCover::hideEvent(QHideEvent *)
{
    if (m_timer)
        killTimer(std::exchange(m_timer, 0));
}

void BusyCover::timerEvent(QTimerEvent *)
{
    m_angle = (m_angle + 6) % 360;
    update();
}

void BusyCover::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    p.setPen(Qt::NoPen);
    p.setBrush(QColor(0x0b, 0x0a, 0x0f, m_overPicture ? 178 : 255));
    p.drawRoundedRect(rect(), em(0.9), em(0.9));
    QRectF ring(0, 0, em(2.4), em(2.4));
    ring.moveCenter(QPointF(width() / 2.0, height() / 2.0 - em(1)));
    p.setBrush(Qt::NoBrush);
    p.setPen(QPen(kit::colors().accent, em(0.3), Qt::SolidLine, Qt::RoundCap));
    p.drawArc(ring, -m_angle * 16, 270 * 16);
    p.setPen(kit::colors().ink);
    p.drawText(QRectF(0, ring.bottom() + em(0.6), width(), em(1.6)), Qt::AlignCenter, m_text);
}
