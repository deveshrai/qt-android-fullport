// Small parts Quarry's Widgets samples share: sizes that follow the font, a flat look for
// the standard widgets, and the few widgets a phone app needs that Qt Widgets doesn't have
// (a switch, a segmented choice, cards, a navigation rail or bar, a toast).
#pragma once

#include <QCheckBox>
#include <QColor>
#include <QFont>
#include <QFrame>
#include <QLabel>
#include <QLayout>
#include <QList>
#include <QScrollArea>
#include <QWidget>

#include <functional>

class QAbstractScrollArea;
class QBoxLayout;
class QGridLayout;
class QStackedWidget;
class QTabBar;
class QTimer;
class QVBoxLayout;
class QVariantAnimation;

namespace kit {

struct Colors
{
    QColor window, ink, base, alternate, button, accent, onAccent, muted, line;
    bool dark = false;
};

// The style, palette, font and style sheet (and the app's own after it); before any widget.
void setup(const Colors &colors, const QString &styleSheet = {});
const Colors &colors();
int em();                          // the app font's line height: every size follows it
inline int em(qreal factor) { return qRound(em() * factor); }
QFont font(qreal factor, int weight = QFont::Normal);
QLabel *label(const QString &text = {}, const QColor &ink = {}, qreal factor = 1, int weight = QFont::Normal);
QLabel *wrapped(const QString &text = {}, const QColor &ink = {}, qreal factor = 1);
void setInk(QWidget *widget, const QColor &ink); // the color of its text
void setPrimary(QWidget *button);                // the page's main action
void underline(QTabBar *tabs);                   // tabs as Android has them: a line under the current one
QScrollArea *strip(QTabBar *tabs);               // the tabs, scrolling sideways when there are too many
void letShrink(QWidget *window);                 // to a phone's width in one step: call when it has its layout
void fingerScroll(QAbstractScrollArea *area);    // Qt Widgets doesn't scroll by finger by itself
void pauseFingerScroll(QAbstractScrollArea *area, bool pause); // while a drag means something else
void clear(QLayout *layout);                     // deletes everything in it
void place(QGridLayout *grid, const QList<QWidget *> &widgets, int columns); // row by row, equal widths

} // namespace kit

// A label that shortens its text with … instead of asking for room.
class ElideLabel : public QLabel
{
    Q_OBJECT
public:
    explicit ElideLabel(QWidget *parent = nullptr) : QLabel(parent) {}
    ElideLabel(const QString &text, const QColor &ink, qreal factor = 1, int weight = QFont::Normal);
    void setElideMode(Qt::TextElideMode mode) { m_mode = mode; }
    QSize minimumSizeHint() const override;

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    Qt::TextElideMode m_mode = Qt::ElideRight;
};

class Dot : public QWidget
{
    Q_OBJECT
public:
    explicit Dot(QWidget *parent = nullptr) : Dot(0.6, parent) {}
    explicit Dot(qreal sizeEm, QWidget *parent = nullptr);
    void setColor(const QColor &color);

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    QColor m_color;
};

// On or off, as on a phone. In a form: a QCheckBox promoted to Switch.
class Switch : public QCheckBox
{
    Q_OBJECT
public:
    explicit Switch(QWidget *parent = nullptr);
    QSize sizeHint() const override;
    QSize minimumSizeHint() const override { return sizeHint(); }

protected:
    void paintEvent(QPaintEvent *event) override;
    bool hitButton(const QPoint &pos) const override { return rect().contains(pos); }
    void checkStateSet() override;

private:
    void slide();
    QVariantAnimation *m_slide;
    qreal m_at = 0;
};

// A row of choices, one picked. In a form: a QWidget promoted to Segmented.
class Segmented : public QWidget
{
    Q_OBJECT
public:
    explicit Segmented(QWidget *parent = nullptr);
    void setItems(const QStringList &items);
    int current() const { return m_current; }
    void setCurrent(int index); // doesn't emit
    void setAccented(bool accented) { m_accented = accented; update(); } // the picked one in the accent color
    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

signals:
    void chosen(int index);

protected:
    void paintEvent(QPaintEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;

private:
    void choose(int index);
    QStringList m_items;
    int m_current = 0;
    bool m_accented = false;
};

// A small rounded label; checkable, it's a filter or a choice.
class Chip : public QAbstractButton
{
    Q_OBJECT
public:
    explicit Chip(QWidget *parent = nullptr) : Chip({}, {}, true, parent) {}
    Chip(const QString &text, const QColor &tint, bool checkable, QWidget *parent = nullptr);
    void setTint(const QColor &tint) { m_tint = tint; update(); }
    QSize sizeHint() const override;
    static void paint(QPainter *painter, const QRectF &rect, const QString &text, const QColor &tint, bool on, bool outlined);
    static QSize sizeFor(const QString &text);

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    QColor m_tint;
};

// A rounded panel, with a title if it has one.
class Card : public QFrame
{
    Q_OBJECT
public:
    explicit Card(QWidget *parent = nullptr); // in a form: a QFrame promoted to Card
    explicit Card(const QString &title, QWidget *parent = nullptr);
    QVBoxLayout *body();
    void setFill(const QColor &fill, const QColor &border, int width = 1);
    QLabel *heading() const { return m_heading; }

signals:
    void clicked();

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;

private:
    QLabel *m_heading = nullptr;
    QColor m_fill, m_border;
    int m_width = 1;
};

// Puts widgets side by side, and on the next line when there's no more room.
class FlowLayout : public QLayout
{
public:
    explicit FlowLayout(int spacing = -1, int lineSpacing = -1);
    ~FlowLayout() override;
    void addItem(QLayoutItem *item) override { m_items.append(item); }
    int count() const override { return int(m_items.size()); }
    QLayoutItem *itemAt(int index) const override { return m_items.value(index); }
    QLayoutItem *takeAt(int index) override { return index >= 0 && index < m_items.size() ? m_items.takeAt(index) : nullptr; }
    Qt::Orientations expandingDirections() const override { return {}; }
    bool hasHeightForWidth() const override { return true; }
    int heightForWidth(int width) const override { return arrange(QRect(0, 0, width, 0), false); }
    QSize sizeHint() const override;
    QSize minimumSize() const override;
    void setGeometry(const QRect &rect) override;

private:
    int arrange(const QRect &rect, bool apply) const;
    QList<QLayoutItem *> m_items;
    int m_gap, m_lineGap;
};

// A page that scrolls: a column of widgets, no wider than `maxEm` (0: as wide as the page).
class ScrollPage : public QScrollArea
{
    Q_OBJECT
public:
    explicit ScrollPage(int maxEm = 0, QWidget *parent = nullptr);
    QVBoxLayout *column() const { return m_column; }
    void setPadded(bool padded) { m_padded = padded; } // margins around it: yes unless told otherwise

signals:
    void widthChanged(int width); // of the column

protected:
    void resizeEvent(QResizeEvent *event) override;

private:
    QVBoxLayout *m_margins, *m_column;
    bool m_padded = true;
    int m_maxEm;
    int m_width = 0;
};

// The app's pages: a rail at the left when the window is wide, a bar along the bottom (as
// Android apps have it, Material 3) when it's narrow.
class NavPane : public QWidget
{
    Q_OBJECT
public:
    explicit NavPane(QWidget *parent = nullptr);
    struct Look
    {
        QColor surface, ink, accent, pill, line;
    };
    void setLooks(const Look &rail, const Look &bar);
    void setLogo(const QString &logo) { m_logo = logo; } // over the rail
    void addPage(const QString &icon, const QString &label);
    void setBadge(int page, int count);
    void setCurrent(int page);
    void setRail(bool rail);
    QColor surface() const { return m_rail ? m_railLook.surface : m_barLook.surface; }
    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

signals:
    void picked(int page);

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;

private:
    QRectF slot(int page) const;
    int pageAt(const QPointF &pos) const;
    struct Page
    {
        QString icon, label;
        int badge = 0;
    };
    QList<Page> m_pages;
    Look m_railLook, m_barLook;
    QString m_logo;
    int m_current = 0, m_pressed = -1;
    bool m_rail = true;
};

// A message over the window that goes away by itself.
class Toast : public QWidget
{
    Q_OBJECT
public:
    explicit Toast(QWidget *window, const QColor &fill = QColor(0x1f, 0x23, 0x28));
    void show(const QString &text, int ms = 3500);
    void setBottom(int margin) { m_bottom = margin; }
    void setFill(const QColor &fill) { m_fill = fill; }

signals:
    void clicked();

protected:
    void paintEvent(QPaintEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    void place();
    QString m_text;
    QColor m_fill;
    QTimer *m_timer;
    QVariantAnimation *m_fade;
    qreal m_opacity = 0;
    int m_bottom = 0;
};

// A window of pages with their navigation, which moves with the window's width.
class Shell : public QWidget
{
    Q_OBJECT
public:
    explicit Shell(QWidget *parent = nullptr); // in a form: a QWidget promoted to Shell
    void setWideFrom(qreal em) { m_wideFromEm = em; } // 40 unless told otherwise
    void setBackHandler(const std::function<bool()> &handler) { m_back = handler; } // true: it went back
    bool goBack(); // Android's Back: what the app wants, then the first page; false: neither
    NavPane *nav() const { return m_nav; }
    void addPage(const QString &icon, const QString &label, QWidget *page);
    void setHeader(QWidget *header);   // always in view, over the pages
    int page() const;
    void showPage(int page);
    bool isWide() const { return m_wide; }
    Toast *toast() const { return m_toast; }

signals:
    void pageChanged(int page);
    void wideChanged(bool wide);

protected:
    void resizeEvent(QResizeEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;
    void paintEvent(QPaintEvent *event) override;

private:
    NavPane *m_nav;
    QStackedWidget *m_pages;
    QGridLayout *m_grid;
    QWidget *m_header = nullptr;
    Toast *m_toast;
    qreal m_wideFromEm = 40;
    std::function<bool()> m_back;
    bool m_wide = true;
};
