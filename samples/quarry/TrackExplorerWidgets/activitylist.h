// The activities, newest first, with the last 30 days' sums, and importing GPX and FIT files.
#pragma once

#include <QStyledItemDelegate>
#include <QWidget>

class Library;

namespace Ui {
class ActivityList;
}

class ActivityDelegate : public QStyledItemDelegate
{
    Q_OBJECT

public:
    ActivityDelegate(const Library *library, QObject *parent) : QStyledItemDelegate(parent), m_library(library) {}
    void paint(QPainter *painter, const QStyleOptionViewItem &option, const QModelIndex &index) const override;
    QSize sizeHint(const QStyleOptionViewItem &option, const QModelIndex &index) const override;

private:
    const Library *m_library;
};

class ActivityList : public QWidget
{
    Q_OBJECT

public:
    explicit ActivityList(QWidget *parent = nullptr);
    ~ActivityList() override;
    void setLibrary(Library *library);
    void setSettingsShown(bool shown); // a phone has a Settings tab instead

signals:
    void opened();
    void showSettings();

private:
    void refresh();
    Ui::ActivityList *ui;
    Library *m_library = nullptr;
};
