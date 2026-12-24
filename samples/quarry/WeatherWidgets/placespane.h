// The saved places, each with its temperature, sky and local time, and a search to add one.
#pragma once

#include "kit.h"

class QLineEdit;
class QListWidget;
class Service;

class PlacesPane : public QWidget
{
    Q_OBJECT
public:
    explicit PlacesPane(Service *service, QWidget *parent = nullptr);

signals:
    void picked();

private:
    void refresh();
    void search();
    Service *m_service;
    QLineEdit *m_search;
    QListWidget *m_results;
    QLabel *m_note;
    QVBoxLayout *m_rows;
};
