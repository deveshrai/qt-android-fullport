// The phone's navigation bar along the bottom, as Android apps have it (Material 3): a
// destination per page, its icon over its name, the current one's icon in a tinted pill.
// The Qt Widgets twin of the QML samples' NavBar.qml.
#pragma once

#include <QColor>
#include <QList>
#include <QWidget>

class NavBar : public QWidget
{
    Q_OBJECT
public:
    explicit NavBar(QWidget *parent = nullptr);

    void addPage(const QString &icon, const QString &label);
    int current() const { return m_current; }
    void setCurrent(int index);
    void setAccent(const QColor &accent);

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

signals:
    void picked(int index);

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;

private:
    int indexAt(const QPoint &pos) const;

    struct Page
    {
        QString icon, label;
    };
    QList<Page> m_pages;
    int m_current = 0;
    int m_pressed = -1;
    QColor m_accent = QColor(0x4f, 0x46, 0xe5);
};
