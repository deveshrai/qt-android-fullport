// A card's details, at the side (the whole window on a phone): title, notes, labels, who's on
// it, the due date, a checklist, and moving it. Saved when it closes. The form is cardpanel.ui.
#pragma once

#include "ui_cardpanel.h"

#include <QVariantMap>
#include <QWidget>

class ScrollPage;
class Store;

class CardPanel : public QWidget
{
    Q_OBJECT
public:
    CardPanel(Store *store, QWidget *window);
    void openCard(const QString &boardId, const QString &cardId);
    void close(); // and save
    void setWide(bool wide);

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;
    void paintEvent(QPaintEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;

private:
    void load();
    void save();
    void place();
    void showChecks();
    void move(int step);

    Store *m_store;
    Ui::CardForm m_form;
    ScrollPage *m_sheet;
    QString m_boardId, m_cardId, m_title;
    QVariantList m_members, m_checks;
    QStringList m_labelIds;
    bool m_wide = true;
};
