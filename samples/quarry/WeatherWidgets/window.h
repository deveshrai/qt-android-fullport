// The window: saved places (a sidebar on a wide screen, a page on a phone) and the pages,
// with tabs along the top.
#pragma once

#include "kit.h"

class PlacesPane;
class QStackedWidget;
class QTabBar;
class Service;

class Window : public QWidget
{
    Q_OBJECT
public:
    explicit Window(Service *service, QWidget *parent = nullptr);
    void showPage(const QString &name);

protected:
    void resizeEvent(QResizeEvent *event) override;
    void keyPressEvent(QKeyEvent *event) override;

private:
    void setWide(bool wide);
    void showError();
    Service *m_service;
    PlacesPane *m_places;
    QWidget *m_sidebar, *m_placesPage;
    QTabBar *m_tabs;
    QStackedWidget *m_pages;
    QLabel *m_error;
    bool m_wide = true;
};
