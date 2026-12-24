// A Nutrition Facts label, as printed on packages in the US.
#pragma once

#include <QVariantMap>
#include <QWidget>

class FactsLabel : public QWidget
{
    Q_OBJECT
public:
    explicit FactsLabel(QWidget *parent = nullptr);
    void setFacts(const QVariantMap &totals, const QVariantList &lines); // lines: Nutrition::label()
    QSize sizeHint() const override;
    bool hasHeightForWidth() const override { return true; }
    int heightForWidth(int width) const override;

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    int draw(QPainter *painter, int width) const; // the height; paints with a painter
    QVariantMap m_totals;
    QVariantList m_lines;
};
