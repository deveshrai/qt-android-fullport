#include "cardlist.h"
#include "kit.h"

#include <QDate>
#include <QKeyEvent>
#include <QLocale>
#include <QMouseEvent>
#include <QPainter>
#include <QScrollBar>
#include <QScroller>
#include <QTimer>

using kit::em;

void CardModel::setCards(const QList<QVariantMap> &cards)
{
    if (cards == m_cards)
        return;
    beginResetModel();
    m_cards = cards;
    endResetModel();
}

QVariant CardModel::data(const QModelIndex &index, int role) const
{
    const QVariantMap &card = m_cards.at(index.row());
    if (role == Qt::DisplayRole)
        return card.value(QStringLiteral("title"));
    return role == CardRole ? QVariant(card) : QVariant();
}

// --- A card ---

static int gap() { return em(0.5); } // under each card

int CardDelegate::layOut(QPainter *p, const QRect &rect, const QVariantMap &card) const
{
    const kit::Colors &c = kit::colors();
    const int in = em(0.6), left = rect.left() + in, width = rect.width() - 2 * in;
    int y = rect.top() + in;

    // Labels.
    int x = left, line = 0;
    for (const QVariant &v : card.value(QStringLiteral("labels")).toList()) {
        const QVariantMap label = v.toMap();
        const QString name = label.value(QStringLiteral("name")).toString();
        const QSize s = Chip::sizeFor(name);
        if (x > left && x + s.width() > left + width) {
            x = left;
            y += line + em(0.2);
        }
        if (p)
            Chip::paint(p, QRect(QPoint(x, y), s), name, QColor(label.value(QStringLiteral("color")).toString()), true, false);
        x += s.width() + em(0.3);
        line = s.height();
    }
    if (line)
        y += line + em(0.35);

    // Title.
    const QString title = card.value(QStringLiteral("title")).toString();
    const QFont font = kit::font(1), bold = kit::font(1, QFont::Bold);
    const QRect box = QFontMetrics(font).boundingRect(QRect(left, y, width, 10000), Qt::TextWordWrap | Qt::TextWrapAnywhere, title);
    if (p) {
        p->setFont(font);
        p->setPen(c.ink);
        p->drawText(QRect(left, y, width, box.height()), Qt::TextWordWrap | Qt::TextWrapAnywhere, title);
    }
    y += box.height();

    // Due, the checklist's progress, and who's on it.
    const QString due = card.value(QStringLiteral("due")).toString(), who = card.value(QStringLiteral("personInitials")).toString();
    const int total = card.value(QStringLiteral("checksTotal")).toInt(), done = card.value(QStringLiteral("checksDone")).toInt();
    if (!due.isEmpty() || total > 0 || !who.isEmpty()) {
        y += em(0.35);
        const int h = who.isEmpty() ? em(1.2) : em(1.6);
        if (p) {
            int at = left;
            auto word = [&](const QString &text, const QColor &ink, const QFont &f) {
                p->setFont(f);
                p->setPen(ink);
                const int w = p->fontMetrics().horizontalAdvance(text);
                const QFontMetrics m(font); // one line for all, though ☰ may come from another font
                p->drawText(at, y + (h + m.ascent() - m.descent()) / 2, text);
                at += w + em(0.6);
            };
            const QString state = card.value(QStringLiteral("dueState")).toString();
            if (!due.isEmpty())
                word(QLocale().toString(QDate::fromString(due, Qt::ISODate), QStringLiteral("d MMM")), Theme::due(state, c.muted), state.isEmpty() ? font : bold);
            if (total > 0)
                word(QStringLiteral("☰ %1/%2").arg(done).arg(total), done == total ? Theme::done : c.muted, font);
            if (!who.isEmpty()) {
                const QRectF face(left + width - h, y, h, h);
                p->setPen(Qt::NoPen);
                p->setBrush(QColor(card.value(QStringLiteral("personColor")).toString()));
                p->drawEllipse(face);
                p->setPen(Qt::white);
                p->setFont(kit::font(0.7, QFont::Bold));
                p->drawText(face, Qt::AlignCenter, who);
            }
        }
        y += h;
    }
    return y + in - rect.top();
}

void CardDelegate::paint(QPainter *p, const QStyleOptionViewItem &option, const QModelIndex &index) const
{
    const QVariantMap card = index.data(CardModel::CardRole).toMap();
    const bool carried = !m_carried.isEmpty() && card.value(QStringLiteral("id")).toString() == m_carried;
    const bool current = option.state & QStyle::State_HasFocus;
    const QRect rect = option.rect.adjusted(0, 0, 0, -gap());
    p->save();
    p->setRenderHint(QPainter::Antialiasing);
    p->setOpacity(carried ? 0.4 : 1);
    p->setPen(carried || current ? kit::colors().accent : kit::colors().line);
    p->setBrush(kit::colors().base);
    p->drawRoundedRect(QRectF(rect).adjusted(0.5, 0.5, -0.5, -0.5), em(0.45), em(0.45));
    layOut(p, rect, card);
    p->restore();
}

QSize CardDelegate::sizeHint(const QStyleOptionViewItem &option, const QModelIndex &index) const
{
    const int width = qMax(em(4), option.rect.width() > 0 ? option.rect.width() : static_cast<const QListView *>(option.widget)->viewport()->width());
    return {width, layOut(nullptr, QRect(0, 0, width, 0), index.data(CardModel::CardRole).toMap()) + gap()};
}

// --- The list ---

CardList::CardList(QWidget *parent)
    : QListView(parent), m_model(new CardModel(this)), m_delegate(new CardDelegate(this)), m_hold(new QTimer(this))
{
    setModel(m_model);
    setItemDelegate(m_delegate);
    setFrameShape(QFrame::NoFrame);
    viewport()->setAutoFillBackground(false);
    setVerticalScrollMode(ScrollPerPixel);
    setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setSelectionMode(NoSelection);
    setMinimumHeight(em(4));
    m_hold->setSingleShot(true);
    m_hold->setInterval(400);
    connect(m_hold, &QTimer::timeout, this, &CardList::beginCarry);
}

void CardList::setCards(const QList<QVariantMap> &cards)
{
    const int at = verticalScrollBar()->value();
    m_model->setCards(cards);
    doItemsLayout();
    verticalScrollBar()->setValue(at);
}

int CardList::rowAt(const QPoint &pos) const
{
    int row = 0;
    for (; row < m_model->rowCount(); ++row)
        if (pos.y() < visualRect(m_model->index(row)).center().y())
            break;
    return row;
}

void CardList::setDropRow(int row)
{
    if (row == m_dropRow)
        return;
    m_dropRow = row;
    viewport()->update();
}

// A finger scrolls the list, which Qt Widgets leaves to QScroller. It gets the finger's
// moves from here rather than by QScroller::grabGesture(), which would take the ones that
// carry a card too.
static bool isFinger(const QMouseEvent *event) { return event->source() != Qt::MouseEventNotSynthesized; }

void CardList::mousePressEvent(QMouseEvent *event)
{
    if (event->button() != Qt::LeftButton)
        return;
    QScroller *scroller = QScroller::scroller(viewport());
    m_moved = scroller->state() == QScroller::Scrolling; // this tap only stops it
    m_pressed = indexAt(event->position().toPoint());
    m_pressPos = m_lastPos = event->globalPosition().toPoint();
    if (isFinger(event)) {
        scroller->handleInput(QScroller::InputPress, event->position(), qint64(event->timestamp()));
        if (m_pressed.isValid() && !m_moved)
            m_hold->start();
    }
}

void CardList::mouseMoveEvent(QMouseEvent *event)
{
    if (!(event->buttons() & Qt::LeftButton))
        return;
    m_lastPos = event->globalPosition().toPoint();
    if (m_carrying) {
        emit carryMoved(m_lastPos);
        return;
    }
    const bool finger = isFinger(event);
    if ((m_lastPos - m_pressPos).manhattanLength() > (finger ? em(0.6) : 8)) {
        m_hold->stop();
        if (!finger && !m_moved && m_pressed.isValid())
            beginCarry();
        m_moved = true;
    }
    if (finger)
        QScroller::scroller(viewport())->handleInput(QScroller::InputMove, event->position(), qint64(event->timestamp()));
}

void CardList::mouseReleaseEvent(QMouseEvent *event)
{
    m_hold->stop();
    if (m_carrying) {
        endCarry(true);
        return;
    }
    if (isFinger(event))
        QScroller::scroller(viewport())->handleInput(QScroller::InputRelease, event->position(), qint64(event->timestamp()));
    if (!m_moved && m_pressed.isValid())
        emit opened(m_pressed.data(CardModel::CardRole).toMap().value(QStringLiteral("id")).toString());
}

void CardList::keyPressEvent(QKeyEvent *event)
{
    if ((event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter) && currentIndex().isValid())
        emit opened(currentIndex().data(CardModel::CardRole).toMap().value(QStringLiteral("id")).toString());
    else
        QListView::keyPressEvent(event);
}

void CardList::beginCarry()
{
    if (m_carrying || !m_pressed.isValid())
        return;
    QScroller::scroller(viewport())->stop();
    const QVariantMap card = m_pressed.data(CardModel::CardRole).toMap();
    m_carrying = true;
    m_delegate->setCarried(card.value(QStringLiteral("id")).toString());
    viewport()->update();
    emit carryStarted(card, m_lastPos);
}

void CardList::endCarry(bool dropped)
{
    m_carrying = false;
    m_delegate->setCarried({});
    viewport()->update();
    emit carryEnded(dropped);
}

void CardList::hideEvent(QHideEvent *event)
{
    m_hold->stop();
    if (m_carrying)
        endCarry(false);
    QListView::hideEvent(event);
}

void CardList::resizeEvent(QResizeEvent *event)
{
    QListView::resizeEvent(event);
    scheduleDelayedItemsLayout(); // titles wrap at the new width
}

void CardList::paintEvent(QPaintEvent *event)
{
    QListView::paintEvent(event);
    QPainter p(viewport());
    const int count = m_model->rowCount();
    if (!count && m_dropRow < 0) {
        p.setPen(kit::colors().muted);
        p.drawText(viewport()->rect(), Qt::AlignCenter, tr("No cards"));
    }
    if (m_dropRow < 0)
        return;
    int y = 0; // the line where a carried card would land
    if (count)
        y = m_dropRow >= count ? visualRect(m_model->index(count - 1)).bottom() - gap() / 2 : visualRect(m_model->index(m_dropRow)).top() - gap() / 2;
    p.setRenderHint(QPainter::Antialiasing);
    p.setPen(Qt::NoPen);
    p.setBrush(kit::colors().accent);
    p.drawRoundedRect(QRectF(0, qMax(0, y - 1), viewport()->width(), 3), 1.5, 1.5);
}
