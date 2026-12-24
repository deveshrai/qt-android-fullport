#include "kit.h"

#include <QApplication>
#include <QGridLayout>
#include <QHash>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QProxyStyle>
#include <QPushButton>
#include <QScrollBar>
#include <QScrollPrepareEvent>
#include <QScroller>
#include <QSlider>
#include <QStackedWidget>
#include <QStyleHints>
#include <QStyleOption>
#include <QTabBar>
#include <QTimer>
#include <QVBoxLayout>
#include <QVariantAnimation>

namespace kit {

static Colors theColors;
const Colors &colors() { return theColors; }

int em()
{
    static const int height = QFontMetrics(QApplication::font()).height();
    return height;
}

QFont font(qreal factor, int weight)
{
    QFont f = QApplication::font();
    if (f.pointSizeF() > 0) // Android's are pixel-sized: scale whichever is set
        f.setPointSizeF(f.pointSizeF() * factor);
    else
        f.setPixelSize(qMax(1, qRound(f.pixelSize() * factor)));
    f.setWeight(QFont::Weight(weight));
    return f;
}

void setInk(QWidget *widget, const QColor &ink)
{
    QPalette p = widget->palette();
    for (auto role : {QPalette::WindowText, QPalette::Text, QPalette::ButtonText})
        p.setColor(role, ink);
    widget->setPalette(p);
}

QLabel *label(const QString &text, const QColor &ink, qreal factor, int weight)
{
    auto l = new QLabel(text);
    l->setFont(font(factor, weight));
    if (ink.isValid())
        setInk(l, ink);
    return l;
}

QLabel *wrapped(const QString &text, const QColor &ink, qreal factor)
{
    QLabel *l = label(text, ink, factor);
    l->setWordWrap(true);
    l->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred); // as wide as it's given
    QSizePolicy p = l->sizePolicy();
    p.setHeightForWidth(true);
    l->setSizePolicy(p);
    return l;
}

void setPrimary(QWidget *button) { button->setProperty("primary", true); }

void underline(QTabBar *tabs)
{
    const Colors &c = theColors;
    tabs->setDrawBase(false);
    tabs->setExpanding(false);
    tabs->setElideMode(Qt::ElideNone);
    tabs->setStyleSheet(QStringLiteral("QTabBar { background: transparent; }"
                                       "QTabBar::tab { color: %1; background: transparent; border: none; border-bottom: 3px solid transparent; padding: %4px %5px; }"
                                       "QTabBar::tab:selected { color: %2; border-bottom-color: %3; }")
                            .arg((c.dark ? QColor(Qt::lightGray) : c.muted).name(), (c.dark ? QColor(Qt::white) : c.accent).name(), c.accent.name())
                            .arg(em(0.45)).arg(em(0.7)));
}

// A layout keeps its window at least as wide as what's in it now. Folding a phone or turning
// it goes from the wide layout to a narrow window at once: held that wide, the window would
// be cut off, and never learn that it's narrow.
void letShrink(QWidget *window)
{
    window->layout()->setSizeConstraint(QLayout::SetNoConstraint);
    window->setMinimumSize(em(17), em(17));
}

QScrollArea *strip(QTabBar *tabs)
{
    underline(tabs);
    tabs->setUsesScrollButtons(false);
    auto area = new QScrollArea;
    area->setWidget(tabs);
    area->setWidgetResizable(true);
    area->setFrameShape(QFrame::NoFrame);
    area->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    area->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    area->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    area->setFixedHeight(em(2.3));
    tabs->setAutoFillBackground(false);
    fingerScroll(area);
    QObject::connect(tabs, &QTabBar::currentChanged, area, [area, tabs](int i) {
        const QRect r = tabs->tabRect(i);
        area->ensureVisible(r.center().x(), r.center().y(), r.width() / 2 + em(2), 0);
    });
    return area;
}

// QScroller scrolls by finger, but its gesture takes a mouse's drags for a finger's as well:
// it's on only while a finger is what presses. A window hears of a press before its widgets.
class FingerScroll : public QObject
{
public:
    static FingerScroll *instance()
    {
        static auto self = new FingerScroll;
        return self;
    }

    void add(QAbstractScrollArea *area)
    {
        QScrollerProperties p = QScroller::scroller(area->viewport())->scrollerProperties();
        // No bouncing past the ends, which Qt draws as an empty strip.
        p.setScrollMetric(QScrollerProperties::VerticalOvershootPolicy, QScrollerProperties::OvershootAlwaysOff);
        p.setScrollMetric(QScrollerProperties::HorizontalOvershootPolicy, QScrollerProperties::OvershootAlwaysOff);
        QScroller::scroller(area->viewport())->setScrollerProperties(p);
        m_areas.insert(area, false);
        connect(area, &QObject::destroyed, this, [this, area] { m_areas.remove(area); });
        apply(area);
    }

    void pause(QAbstractScrollArea *area, bool paused)
    {
        m_areas[area] = paused;
        apply(area);
    }

protected:
    bool eventFilter(QObject *watched, QEvent *event) override
    {
        if (event->type() == QEvent::MouseButtonPress && watched->isWindowType()) {
            const bool finger = static_cast<QMouseEvent *>(event)->source() != Qt::MouseEventNotSynthesized;
            if (finger != m_finger) {
                m_finger = finger;
                for (auto it = m_areas.cbegin(); it != m_areas.cend(); ++it)
                    apply(it.key());
            }
        }
        return event->type() == QEvent::ScrollPrepare && startsOnSlider(watched, static_cast<QScrollPrepareEvent *>(event));
    }

private:
    FingerScroll() : QObject(qApp) { qApp->installEventFilter(this); }

    // Qt never scrolls from a slider. But on a page that scrolls up and down, a finger that goes
    // up or down from one that lies sideways means the page; sideways, it still means the slider.
    bool startsOnSlider(QObject *viewport, QScrollPrepareEvent *event) const
    {
        const auto area = qobject_cast<QAbstractScrollArea *>(viewport->parent());
        if (!area || !m_areas.contains(area) || area->horizontalScrollBar()->maximum() > 0)
            return false;
        const auto slider = qobject_cast<QSlider *>(area->viewport()->childAt(event->startPos().toPoint()));
        if (!slider || slider->orientation() != Qt::Horizontal)
            return false;
        event->setViewportSize(area->viewport()->size());
        event->setContentPosRange(QRectF(0, 0, 0, area->verticalScrollBar()->maximum()));
        event->setContentPos(QPointF(0, area->verticalScrollBar()->value()));
        event->accept();
        return true;
    }

    void apply(QAbstractScrollArea *area) const
    {
        if (m_finger && !m_areas.value(area))
            QScroller::grabGesture(area->viewport(), QScroller::LeftMouseButtonGesture);
        else
            QScroller::ungrabGesture(area->viewport());
    }

    QHash<QAbstractScrollArea *, bool> m_areas; // and whether it's paused
    bool m_finger = false;
};

void fingerScroll(QAbstractScrollArea *area) { FingerScroll::instance()->add(area); }
void pauseFingerScroll(QAbstractScrollArea *area, bool pause) { FingerScroll::instance()->pause(area, pause); }

void clear(QLayout *layout)
{
    while (QLayoutItem *item = layout->takeAt(0)) {
        if (QWidget *w = item->widget()) {
            w->hide();
            w->deleteLater(); // it may be the one whose click got us here
        } else if (QLayout *l = item->layout()) {
            clear(l);
        }
        delete item;
    }
}

void place(QGridLayout *grid, const QList<QWidget *> &widgets, int columns)
{
    while (QLayoutItem *item = grid->takeAt(0))
        delete item;
    for (int c = 0; c < grid->columnCount(); ++c)
        grid->setColumnStretch(c, c < columns ? 1 : 0);
    for (int i = 0; i < widgets.size(); ++i)
        grid->addWidget(widgets.at(i), i / columns, i % columns);
    for (int c = 0; c < columns; ++c)
        grid->setColumnStretch(c, 1);
}

// Fusion, with a flat combo box, slider and check box to go with the style sheet's buttons.
class FlatStyle : public QProxyStyle
{
public:
    int styleHint(StyleHint hint, const QStyleOption *option, const QWidget *widget, QStyleHintReturn *data) const override
    {
        if (hint == SH_Slider_AbsoluteSetButtons) // the handle comes to where it's pressed, and follows
            return Qt::LeftButton;
        return QProxyStyle::styleHint(hint, option, widget, data);
    }
    FlatStyle() : QProxyStyle(QStringLiteral("Fusion")) {}

    void drawComplexControl(ComplexControl control, const QStyleOptionComplex *option, QPainter *p, const QWidget *widget) const override
    {
        if (const auto slider = qstyleoption_cast<const QStyleOptionSlider *>(option); control == CC_Slider && slider && slider->orientation == Qt::Horizontal) {
            paintSlider(slider, p, widget);
            return;
        }
        const auto combo = qstyleoption_cast<const QStyleOptionComboBox *>(option);
        if (control != CC_ComboBox || !combo || combo->editable)
            return QProxyStyle::drawComplexControl(control, option, p, widget);
        p->save();
        p->setRenderHint(QPainter::Antialiasing);
        const bool enabled = option->state & State_Enabled;
        p->setPen(option->state & State_HasFocus ? theColors.accent : theColors.line);
        p->setBrush(theColors.button);
        p->drawRoundedRect(QRectF(option->rect).adjusted(0.5, 0.5, -0.5, -0.5), em(0.4), em(0.4));
        const QPointF at(option->rect.right() - em(0.8), option->rect.center().y() + 0.5);
        const qreal a = em(0.25);
        p->setPen(QPen(enabled ? theColors.ink : theColors.muted, qMax(1.5, em() / 12.0), Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
        p->drawPolyline(QPolygonF({at + QPointF(-a, -a / 2), at + QPointF(0, a / 2), at + QPointF(a, -a / 2)}));
        p->restore();
    }

    void paintSlider(const QStyleOptionSlider *option, QPainter *p, const QWidget *widget) const
    {
        const QRectF knob = subControlRect(CC_Slider, option, SC_SliderHandle, widget);
        const qreal h = em(0.3), d = em(1.1), y = option->rect.center().y() + 0.5;
        const bool enabled = option->state & State_Enabled;
        p->save();
        p->setRenderHint(QPainter::Antialiasing);
        p->setPen(Qt::NoPen);
        p->setBrush(theColors.line);
        p->drawRoundedRect(QRectF(option->rect.left(), y - h / 2, option->rect.width(), h), h / 2, h / 2);
        p->setBrush(enabled ? theColors.accent : theColors.muted);
        p->drawRoundedRect(QRectF(option->rect.left(), y - h / 2, knob.center().x() - option->rect.left(), h), h / 2, h / 2);
        const bool active = option->state & State_HasFocus || option->state & State_Sunken;
        p->setPen(QPen(enabled ? theColors.accent : theColors.muted, active ? 3 : 2));
        p->setBrush(Qt::white);
        p->drawEllipse(QRectF(knob.center().x() - d / 2, y - d / 2, d, d).adjusted(1.5, 1.5, -1.5, -1.5));
        p->restore();
    }

    void drawPrimitive(PrimitiveElement element, const QStyleOption *option, QPainter *p, const QWidget *widget) const override
    {
        if (element != PE_IndicatorCheckBox)
            return QProxyStyle::drawPrimitive(element, option, p, widget);
        const bool on = option->state & State_On, enabled = option->state & State_Enabled;
        const QColor accent = enabled ? theColors.accent : theColors.muted;
        const QRectF r = QRectF(option->rect).adjusted(1, 1, -1, -1);
        p->save();
        p->setRenderHint(QPainter::Antialiasing);
        p->setPen(QPen(on || option->state & State_HasFocus ? accent : theColors.muted, 1.5));
        p->setBrush(on ? accent : theColors.base);
        p->drawRoundedRect(r, em(0.2), em(0.2));
        if (on) {
            p->setPen(QPen(theColors.onAccent, qMax(1.5, r.width() / 7), Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
            p->drawPolyline(QPolygonF({r.topLeft() + QPointF(r.width() * 0.25, r.height() * 0.52), r.topLeft() + QPointF(r.width() * 0.43, r.height() * 0.7),
                                       r.topLeft() + QPointF(r.width() * 0.76, r.height() * 0.32)}));
        }
        p->restore();
    }

    int pixelMetric(PixelMetric metric, const QStyleOption *option, const QWidget *widget) const override
    {
        if (metric == PM_SliderLength || metric == PM_SliderThickness || metric == PM_SliderControlThickness
            || metric == PM_IndicatorWidth || metric == PM_IndicatorHeight || metric == PM_ButtonIconSize)
            return em(1.1);
        return QProxyStyle::pixelMetric(metric, option, widget);
    }

    QSize sizeFromContents(ContentsType type, const QStyleOption *option, const QSize &size, const QWidget *widget) const override
    {
        QSize s = QProxyStyle::sizeFromContents(type, option, size, widget);
        if (type == CT_ComboBox)
            s.setHeight(qMax(s.height(), em(1.75)));
        return s;
    }
};

void setup(const Colors &c, const QString &styleSheet)
{
    theColors = c;
    // With a style sheet, a widget loses the font and colors it was given when its page is put
    // into another one, unless this is set.
    QCoreApplication::setAttribute(Qt::AA_UseStyleSheetPropagationInWidgetStyles);
    QApplication::setStyle(new FlatStyle);
    // The app's own colors whatever the system's mode; this also picks the status bar's icons.
    QGuiApplication::styleHints()->setColorScheme(c.dark ? Qt::ColorScheme::Dark : Qt::ColorScheme::Light);
    QPalette p;
    auto set = [&p](QPalette::ColorRole role, const QColor &color) { p.setColor(role, color); };
    set(QPalette::Window, c.window);
    set(QPalette::WindowText, c.ink);
    set(QPalette::Base, c.base);
    set(QPalette::AlternateBase, c.alternate);
    set(QPalette::Text, c.ink);
    set(QPalette::Button, c.button);
    set(QPalette::ButtonText, c.ink);
    set(QPalette::Highlight, c.accent);
    set(QPalette::HighlightedText, c.onAccent);
    set(QPalette::Accent, c.accent);
    set(QPalette::Link, c.accent);
    set(QPalette::PlaceholderText, c.muted);
    set(QPalette::Light, c.dark ? c.button.lighter(140) : QColor(Qt::white));
    set(QPalette::Midlight, c.dark ? c.button.lighter(120) : c.button.lighter(104));
    set(QPalette::Mid, c.line);
    set(QPalette::Dark, c.dark ? c.window.darker(130) : c.button.darker(140));
    set(QPalette::Shadow, c.dark ? QColor(Qt::black) : c.button.darker(170));
    set(QPalette::ToolTipBase, c.dark ? c.button : c.ink);
    set(QPalette::ToolTipText, c.dark ? c.ink : QColor(Qt::white));
    for (auto role : {QPalette::WindowText, QPalette::Text, QPalette::ButtonText})
        p.setColor(QPalette::Disabled, role, c.muted);
    p.setColor(QPalette::Disabled, QPalette::Highlight, c.line); // a disabled slider
    p.setColor(QPalette::Disabled, QPalette::Accent, c.line);
    QApplication::setPalette(p);
    QApplication::setFont(QApplication::font()); // one size everywhere: Android has one per widget

    const int e = em();
    QString sheet;
#ifdef Q_OS_ANDROID
    // Android gives a dialog no frame: without one it's lost on the page behind it.
    sheet = QStringLiteral("QDialog { background: %1; border: 1px solid %2; }").arg(c.base.name(), (c.dark ? c.line.lighter(130) : c.muted).name());
#endif
    qApp->setStyleSheet(sheet + QStringLiteral(R"(
QPushButton { background: %1; color: %2; border: 1px solid %3; border-radius: %6px; padding: %7px %8px; }
QPushButton:hover { background: %9; }
QPushButton:pressed, QPushButton:checked { background: %4; color: %5; border-color: %4; }
QPushButton:disabled { color: %10; }
QPushButton[primary="true"] { background: %4; color: %5; border-color: %4; }
QPushButton[primary="true"]:pressed { background: %11; }
QPushButton[primary="true"]:disabled { background: %3; color: %10; border-color: %3; }
QToolButton { background: transparent; color: %2; border: none; border-radius: %6px; padding: %7px; }
QToolButton:hover, QToolButton:pressed { background: %9; }
QLineEdit, QPlainTextEdit { background: %12; color: %2; border: 1px solid %3; border-radius: %6px; padding: %7px;
    selection-background-color: %4; selection-color: %5; }
QLineEdit:focus, QPlainTextEdit:focus { border-color: %4; }
QScrollArea { background: transparent; border: none; }
QScrollBar:vertical { background: transparent; width: %13px; margin: 0; }
QScrollBar:horizontal { background: transparent; height: %13px; margin: 0; }
QScrollBar::handle { background: %3; border-radius: %14px; min-height: %8px; min-width: %8px; }
QScrollBar::add-line, QScrollBar::sub-line { width: 0; height: 0; }
QScrollBar::add-page, QScrollBar::sub-page { background: transparent; }
)")
                            .arg(c.button.name(), c.ink.name(), c.line.name(), c.accent.name(), c.onAccent.name())
                            .arg(e * 2 / 5).arg(e * 3 / 10).arg(e * 9 / 10)
                            .arg((c.dark ? c.button.lighter(125) : c.button.darker(106)).name(), c.muted.name(), c.accent.darker(120).name(), c.base.name())
                            .arg(qMax(6, e * 2 / 5)).arg(qMax(6, e * 2 / 5) / 2) + styleSheet);
}

} // namespace kit

using kit::em;

// --- ElideLabel ---

ElideLabel::ElideLabel(const QString &text, const QColor &ink, qreal factor, int weight)
    : QLabel(text)
{
    setFont(kit::font(factor, weight));
    if (ink.isValid())
        kit::setInk(this, ink);
}

QSize ElideLabel::minimumSizeHint() const { return {fontMetrics().averageCharWidth() * 3, fontMetrics().height()}; }

void ElideLabel::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setPen(palette().color(QPalette::WindowText));
    p.drawText(contentsRect(), int(alignment()) | Qt::TextSingleLine, fontMetrics().elidedText(text(), m_mode, contentsRect().width()));
}

// --- Dot ---

Dot::Dot(qreal sizeEm, QWidget *parent)
    : QWidget(parent)
{
    setFixedSize(em(sizeEm), em(sizeEm));
}

void Dot::setColor(const QColor &color)
{
    m_color = color;
    update();
}

void Dot::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    p.setPen(Qt::NoPen);
    p.setBrush(m_color);
    p.drawEllipse(rect());
}

// --- Switch ---

Switch::Switch(QWidget *parent)
    : QCheckBox(parent), m_slide(new QVariantAnimation(this))
{
    setCursor(Qt::PointingHandCursor);
    setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    m_slide->setDuration(140);
    connect(m_slide, &QVariantAnimation::valueChanged, this, [this](const QVariant &v) { m_at = v.toReal(); update(); });
    connect(this, &QCheckBox::toggled, this, &Switch::slide);
}

// Also when the app sets it with its signals blocked.
void Switch::checkStateSet()
{
    QCheckBox::checkStateSet();
    slide();
}

void Switch::slide()
{
    const qreal to = isChecked() ? 1 : 0;
    m_slide->stop();
    if (isVisible() && m_at != to) {
        m_slide->setStartValue(m_at);
        m_slide->setEndValue(to);
        m_slide->start();
    } else {
        m_at = to;
        update();
    }
}

QSize Switch::sizeHint() const { return {em(2.9), em(1.6)}; }

void Switch::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    const kit::Colors &c = kit::colors();
    const QRectF track = QRectF(rect()).adjusted(1, 1, -1, -1);
    const qreal r = track.height() / 2, on = m_at;
    auto mix = [on](const QColor &a, const QColor &b) {
        return QColor::fromRgbF(float(a.redF() + (b.redF() - a.redF()) * on), float(a.greenF() + (b.greenF() - a.greenF()) * on),
                                float(a.blueF() + (b.blueF() - a.blueF()) * on));
    };
    p.setOpacity(isEnabled() ? 1 : 0.4);
    p.setPen(hasFocus() ? QPen(c.accent, 2) : QPen(Qt::NoPen));
    p.setBrush(mix(c.line, c.accent));
    p.drawRoundedRect(track, r, r);
    p.setPen(Qt::NoPen);
    p.setBrush(Qt::white);
    const qreal knob = track.height() - em(0.3);
    p.drawEllipse(QRectF(track.left() + em(0.15) + (track.width() - em(0.3) - knob) * on, track.center().y() - knob / 2, knob, knob));
}

// --- Segmented ---

Segmented::Segmented(QWidget *parent)
    : QWidget(parent)
{
    setFocusPolicy(Qt::StrongFocus);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    setCursor(Qt::PointingHandCursor);
}

void Segmented::setItems(const QStringList &items)
{
    m_items = items;
    updateGeometry();
    update();
}

void Segmented::setCurrent(int index)
{
    m_current = index;
    update();
}

void Segmented::choose(int index)
{
    if (index < 0 || index >= m_items.size() || index == m_current)
        return;
    setCurrent(index);
    emit chosen(index);
}

QSize Segmented::sizeHint() const
{
    int widest = 0;
    for (const QString &i : m_items)
        widest = qMax(widest, fontMetrics().horizontalAdvance(i));
    return {int(m_items.size()) * (widest + em()), em(2.1)};
}

QSize Segmented::minimumSizeHint() const { return {int(m_items.size()) * em(1.6), em(2.1)}; }

void Segmented::mouseReleaseEvent(QMouseEvent *event)
{
    if (!m_items.isEmpty() && rect().contains(event->position().toPoint()))
        choose(event->position().toPoint().x() * int(m_items.size()) / qMax(1, width()));
}

void Segmented::keyPressEvent(QKeyEvent *event)
{
    if (event->key() == Qt::Key_Left)
        choose(m_current - 1);
    else if (event->key() == Qt::Key_Right)
        choose(m_current + 1);
    else
        QWidget::keyPressEvent(event);
}

void Segmented::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    const kit::Colors &c = kit::colors();
    p.setOpacity(isEnabled() ? 1 : 0.4);
    p.setPen(hasFocus() ? QPen(c.accent, 1) : QPen(Qt::NoPen));
    p.setBrush(c.alternate);
    p.drawRoundedRect(QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5), em(0.5), em(0.5));
    const qreal gap = em(0.15), w = (width() - gap) / qMax(1, int(m_items.size()));
    for (int i = 0; i < m_items.size(); ++i) {
        const QRectF r(gap + i * w, gap, w - gap, height() - 2 * gap);
        const bool on = i == m_current;
        if (on) {
            p.setPen(m_accented ? c.accent : c.line);
            p.setBrush(m_accented ? c.accent : c.base);
            p.drawRoundedRect(r.adjusted(0.5, 0.5, -0.5, -0.5), em(0.4), em(0.4));
        }
        QFont f = kit::font(1, on ? QFont::DemiBold : QFont::Normal);
        // A long word gets smaller rather than cut.
        const qreal need = QFontMetricsF(f).horizontalAdvance(m_items.at(i));
        if (need > r.width() - em(0.2))
            f = kit::font(qMax(0.7, (r.width() - em(0.2)) / need), f.weight());
        p.setFont(f);
        p.setPen(on ? (m_accented ? c.onAccent : c.ink) : c.muted);
        p.drawText(r, Qt::AlignCenter, QFontMetricsF(f).elidedText(m_items.at(i), Qt::ElideRight, r.width()));
    }
}

// --- Chip ---

Chip::Chip(const QString &text, const QColor &tint, bool checkable, QWidget *parent)
    : QAbstractButton(parent), m_tint(tint)
{
    setText(text);
    setCheckable(checkable);
    setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    if (checkable)
        setCursor(Qt::PointingHandCursor);
    else
        setAttribute(Qt::WA_TransparentForMouseEvents);
}

QSize Chip::sizeFor(const QString &text)
{
    const QFontMetrics m(kit::font(0.85, QFont::DemiBold));
    return {m.horizontalAdvance(text) + em(0.9), m.height() + em(0.3)};
}

QSize Chip::sizeHint() const { return sizeFor(text()) + (isCheckable() ? QSize(em(0.2), em(0.3)) : QSize()); }

void Chip::paint(QPainter *p, const QRectF &rect, const QString &text, const QColor &tint, bool on, bool outlined)
{
    const kit::Colors &c = kit::colors();
    p->save();
    p->setRenderHint(QPainter::Antialiasing);
    QColor fill = tint;
    fill.setAlphaF(0.16f);
    p->setPen(outlined ? QPen(on ? tint : c.line) : QPen(Qt::NoPen));
    p->setBrush(on ? QBrush(fill) : QBrush(Qt::NoBrush));
    const QRectF r = rect.adjusted(0.5, 0.5, -0.5, -0.5);
    p->drawRoundedRect(r, r.height() / 2, r.height() / 2);
    p->setPen(on ? (c.dark ? tint.lighter(140) : tint.darker(140)) : c.muted);
    p->setFont(kit::font(0.85, QFont::DemiBold));
    p->drawText(rect, Qt::AlignCenter, text);
    p->restore();
}

void Chip::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    paint(&p, rect(), text(), m_tint, !isCheckable() || isChecked(), isCheckable());
}

// --- Card ---

Card::Card(QWidget *parent)
    : QFrame(parent), m_fill(kit::colors().base), m_border(kit::colors().line)
{
}

Card::Card(const QString &title, QWidget *parent)
    : Card(parent)
{
    if (title.isEmpty())
        return;
    m_heading = new ElideLabel(title, kit::colors().ink, 1.05, QFont::Bold);
    body()->addWidget(m_heading);
}

// A form brings its own layout; a card made in code gets one the first time it's asked for.
QVBoxLayout *Card::body()
{
    if (!layout()) {
        auto column = new QVBoxLayout(this);
        column->setContentsMargins(em(), em(0.9), em(), em(0.9));
        column->setSpacing(em(0.4));
    }
    return static_cast<QVBoxLayout *>(layout());
}

void Card::setFill(const QColor &fill, const QColor &border, int width)
{
    m_fill = fill;
    m_border = border;
    m_width = width;
    update();
}

void Card::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    p.setPen(m_border.alpha() ? QPen(m_border, m_width) : QPen(Qt::NoPen));
    p.setBrush(m_fill);
    const qreal in = m_width / 2.0;
    p.drawRoundedRect(QRectF(rect()).adjusted(in, in, -in, -in), em(0.7), em(0.7));
}

void Card::mousePressEvent(QMouseEvent *event) { event->accept(); }

void Card::mouseReleaseEvent(QMouseEvent *event)
{
    if (rect().contains(event->position().toPoint()))
        emit clicked();
}

// --- FlowLayout ---

FlowLayout::FlowLayout(int spacing, int lineSpacing)
    : m_gap(spacing >= 0 ? spacing : em(0.4)), m_lineGap(lineSpacing >= 0 ? lineSpacing : m_gap)
{
    setContentsMargins(0, 0, 0, 0);
}

FlowLayout::~FlowLayout() { qDeleteAll(m_items); }

int FlowLayout::arrange(const QRect &rect, bool apply) const
{
    const QMargins m = contentsMargins();
    const QRect area = rect.marginsRemoved(m);
    int x = area.x(), y = area.y(), line = 0;
    for (QLayoutItem *item : m_items) {
        if (item->isEmpty()) // hidden
            continue;
        const QSize s(qMin(item->sizeHint().width(), qMax(1, area.width())), item->sizeHint().height());
        if (x > area.x() && x + s.width() > area.right() + 1) {
            x = area.x();
            y += line + m_lineGap;
            line = 0;
        }
        if (apply)
            item->setGeometry(QRect(QPoint(x, y), s));
        x += s.width() + m_gap;
        line = qMax(line, s.height());
    }
    return y + line - rect.y() + m.bottom();
}

QSize FlowLayout::sizeHint() const
{
    int w = 0, h = 0;
    for (QLayoutItem *item : m_items) {
        w += item->sizeHint().width() + m_gap;
        h = qMax(h, item->sizeHint().height());
    }
    return {w, h};
}

QSize FlowLayout::minimumSize() const
{
    QSize s;
    for (QLayoutItem *item : m_items)
        s = s.expandedTo(item->minimumSize());
    return s;
}

void FlowLayout::setGeometry(const QRect &rect)
{
    QLayout::setGeometry(rect);
    arrange(rect, true);
}

// --- ScrollPage ---

ScrollPage::ScrollPage(int maxEm, QWidget *parent)
    : QScrollArea(parent), m_maxEm(maxEm)
{
    auto content = new QWidget;
    m_margins = new QVBoxLayout(content);
    m_margins->setSpacing(0);
    m_column = new QVBoxLayout;
    m_column->setSpacing(em());
    m_margins->addLayout(m_column);
    m_margins->addStretch(); // a short page stays at the top
    setWidget(content);
    content->setAutoFillBackground(false); // the window's color shows
    setWidgetResizable(true);
    setFrameShape(QFrame::NoFrame);
    setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    kit::fingerScroll(this);
}

void ScrollPage::resizeEvent(QResizeEvent *event)
{
    if (!m_padded) {
        m_margins->setContentsMargins(0, 0, 0, 0);
        QScrollArea::resizeEvent(event);
        return;
    }
    const int room = viewport()->width() - 2 * em();
    const int w = m_maxEm > 0 ? qMin(room, em(m_maxEm)) : room;
    m_margins->setContentsMargins(em(), em(), viewport()->width() - em() - w, em());
    if (w != m_width) {
        m_width = w;
        emit widthChanged(w);
    }
    QScrollArea::resizeEvent(event);
}

// --- NavPane ---

NavPane::NavPane(QWidget *parent)
    : QWidget(parent)
{
    const kit::Colors &c = kit::colors();
    QColor pill = c.accent;
    pill.setAlphaF(0.16f);
    m_railLook = m_barLook = {c.base, c.muted, c.accent, pill, c.line};
    setRail(true);
}

void NavPane::setLooks(const Look &rail, const Look &bar)
{
    m_railLook = rail;
    m_barLook = bar;
    update();
}

void NavPane::addPage(const QString &icon, const QString &label)
{
    m_pages.append({icon, label, 0});
    updateGeometry();
}

void NavPane::setBadge(int page, int count)
{
    if (m_pages[page].badge == count)
        return;
    m_pages[page].badge = count;
    update();
}

void NavPane::setCurrent(int page)
{
    m_current = page;
    update();
}

void NavPane::setRail(bool rail)
{
    m_rail = rail;
    setSizePolicy(rail ? QSizePolicy::Fixed : QSizePolicy::Expanding, rail ? QSizePolicy::Expanding : QSizePolicy::Fixed);
    updateGeometry();
    update();
}

QSize NavPane::sizeHint() const { return m_rail ? QSize(em(5.6), em(12)) : QSize(em(4.5 * m_pages.size()), em(4)); }
QSize NavPane::minimumSizeHint() const { return m_rail ? QSize(em(5.6), em(3.7 * m_pages.size())) : QSize(em(3.0 * m_pages.size()), em(4)); }

QRectF NavPane::slot(int page) const
{
    if (m_rail)
        return QRectF(0, em(m_logo.isEmpty() ? 0.8 : 3.6) + page * em(3.7), width(), em(3.7));
    const qreal w = qreal(width()) / qMax(1, int(m_pages.size()));
    return QRectF(page * w, 0, w, height());
}

int NavPane::pageAt(const QPointF &pos) const
{
    for (int i = 0; i < m_pages.size(); ++i)
        if (slot(i).contains(pos))
            return i;
    return -1;
}

void NavPane::mousePressEvent(QMouseEvent *event)
{
    m_pressed = pageAt(event->position());
    update();
}

void NavPane::mouseReleaseEvent(QMouseEvent *event)
{
    const int page = pageAt(event->position());
    const bool tapped = page >= 0 && page == m_pressed;
    m_pressed = -1;
    update();
    if (tapped)
        emit picked(page);
}

void NavPane::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    const Look &look = m_rail ? m_railLook : m_barLook;
    p.fillRect(rect(), look.surface);
    p.fillRect(m_rail ? QRect(width() - 1, 0, 1, height()) : QRect(0, 0, width(), 1), look.line);
    if (m_rail && !m_logo.isEmpty()) {
        p.setFont(kit::font(1.8));
        p.setPen(look.ink);
        p.drawText(QRectF(0, em(0.8), width(), em(2.4)), Qt::AlignCenter, m_logo);
    }
    for (int i = 0; i < m_pages.size(); ++i) {
        const Page &page = m_pages.at(i);
        const bool on = i == m_current;
        const QRectF r = slot(i);
        const qreal cx = r.center().x();
        const QRectF pill(cx - em(1.7), r.top() + (m_rail ? em(0.2) : em(0.55)), em(3.4), em(1.75));
        if (on || i == m_pressed) {
            p.setPen(Qt::NoPen);
            p.setBrush(look.pill);
            p.setOpacity(on ? 1 : 0.6);
            p.drawRoundedRect(pill, pill.height() / 2, pill.height() / 2);
        }
        p.setOpacity(on ? 1.0 : 0.75);
        p.setFont(kit::font(1.25));
        p.setPen(look.ink);
        p.drawText(pill, Qt::AlignCenter, page.icon);
        p.setOpacity(1.0);
        if (page.badge > 0) {
            p.setFont(kit::font(0.7, QFont::Bold));
            const QString n = QString::number(page.badge);
            const qreal h = em(0.95), w = qMax<qreal>(h, p.fontMetrics().horizontalAdvance(n) + em(0.4));
            const QRectF b(cx + em(0.35), pill.top() - em(0.15), w, h);
            p.setPen(Qt::NoPen);
            p.setBrush(QColor(0xdc, 0x26, 0x26));
            p.drawRoundedRect(b, h / 2, h / 2);
            p.setPen(Qt::white);
            p.drawText(b, Qt::AlignCenter, n);
        }
        p.setFont(kit::font(0.8, on ? QFont::DemiBold : QFont::Normal));
        p.setPen(on ? look.accent : look.ink);
        p.drawText(QRectF(r.left(), pill.bottom() + em(0.1), r.width(), em(1.2)), Qt::AlignHCenter | Qt::AlignTop,
                   p.fontMetrics().elidedText(page.label, Qt::ElideRight, int(r.width() - 4)));
    }
}

// --- Toast ---

Toast::Toast(QWidget *window, const QColor &fill)
    : QWidget(window), m_fill(fill), m_timer(new QTimer(this)), m_fade(new QVariantAnimation(this))
{
    hide();
    window->installEventFilter(this);
    m_timer->setSingleShot(true);
    m_fade->setDuration(200);
    connect(m_fade, &QVariantAnimation::valueChanged, this, [this](const QVariant &v) { m_opacity = v.toReal(); update(); });
    connect(m_fade, &QVariantAnimation::finished, this, [this] { setVisible(m_opacity > 0); });
    connect(m_timer, &QTimer::timeout, this, [this] {
        m_fade->setStartValue(m_opacity);
        m_fade->setEndValue(0.0);
        m_fade->start();
    });
}

void Toast::show(const QString &text, int ms)
{
    m_text = text;
    place();
    raise();
    m_fade->stop();
    m_fade->setStartValue(m_opacity);
    m_fade->setEndValue(1.0);
    QWidget::show();
    m_fade->start();
    m_timer->start(ms);
}

void Toast::place()
{
    const QRect in = parentWidget()->contentsRect();
    const int room = in.width() - em(2);
    const QRect text = fontMetrics().boundingRect(QRect(0, 0, room - em(2), 10000), Qt::TextWordWrap, m_text);
    const QSize s(text.width() + em(2), text.height() + em());
    setGeometry(QRect(QPoint(in.x() + (in.width() - s.width()) / 2, in.bottom() - s.height() - em() - m_bottom), s));
}

void Toast::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    p.setOpacity(m_opacity);
    p.setPen(Qt::NoPen);
    p.setBrush(m_fill);
    p.drawRoundedRect(rect(), em(0.6), em(0.6));
    p.setPen(Qt::white);
    p.drawText(rect().adjusted(em(), 0, -em(), 0), Qt::AlignCenter | Qt::TextWordWrap, m_text);
}

void Toast::mouseReleaseEvent(QMouseEvent *)
{
    m_timer->start(0);
    emit clicked();
}

bool Toast::eventFilter(QObject *watched, QEvent *event)
{
    if (event->type() == QEvent::Resize && isVisible())
        place();
    return QWidget::eventFilter(watched, event);
}

// --- Shell ---

Shell::Shell(QWidget *parent)
    : QWidget(parent), m_nav(new NavPane), m_pages(new QStackedWidget), m_grid(new QGridLayout(this)), m_toast(new Toast(this))
{
    m_grid->setContentsMargins(0, 0, 0, 0);
    m_grid->setSpacing(0);
    m_grid->setColumnStretch(1, 1);
    m_grid->setRowStretch(1, 1);
    m_grid->addWidget(m_nav, 0, 0, 2, 1);
    m_grid->addWidget(m_pages, 1, 1);
    kit::letShrink(this);
    connect(m_nav, &NavPane::picked, this, &Shell::showPage);
}

void Shell::addPage(const QString &icon, const QString &label, QWidget *page)
{
    m_nav->addPage(icon, label);
    m_pages->addWidget(page);
}

void Shell::setHeader(QWidget *header)
{
    m_header = header;
    m_grid->addWidget(header, 0, 1);
}

// The rail's color goes on under Android's gesture bar.
void Shell::paintEvent(QPaintEvent *)
{
    const QRect nav = m_nav->geometry();
    QPainter(this).fillRect(QRect(nav.left(), nav.top(), nav.width(), height() - nav.top()), m_nav->surface());
}

int Shell::page() const { return m_pages->currentIndex(); }

void Shell::showPage(int page)
{
    m_nav->setCurrent(page);
    m_pages->setCurrentIndex(page);
    emit pageChanged(page);
}

void Shell::resizeEvent(QResizeEvent *event)
{
    const bool wide = width() >= em(m_wideFromEm);
    if (wide != m_wide) {
        m_wide = wide;
        m_nav->setRail(wide);
        m_grid->removeWidget(m_nav);
        if (wide)
            m_grid->addWidget(m_nav, 0, 0, 2, 1);
        else
            m_grid->addWidget(m_nav, 2, 0, 1, 2);
        m_toast->setBottom(wide ? 0 : em(4));
        emit wideChanged(wide);
    }
    QWidget::resizeEvent(event);
}

bool Shell::goBack()
{
    if (m_back && m_back())
        return true;
    if (page() == 0)
        return false;
    showPage(0);
    return true;
}

void Shell::keyPressEvent(QKeyEvent *event)
{
    if (event->key() != Qt::Key_Back || !goBack())
        QWidget::keyPressEvent(event); // ignores it, and Android puts the app away
}
