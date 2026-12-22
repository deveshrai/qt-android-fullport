// The window: a dark sidebar on a wide screen, a tab bar along the bottom on a phone, and the
// five pages. Any page that writes says so, and the others refresh.
#pragma once
#include <QMainWindow>

class QListWidget;
class QStackedWidget;
class NavBar;
class DashboardPage;
class TimePage;
class InvoicesPage;
class ClientsPage;
class SettingsPage;

class MainWindow : public QMainWindow
{
    Q_OBJECT
public:
    explicit MainWindow(QWidget *parent = nullptr);
    void showPage(int index);
    void openInvoice(qint64 id);

protected:
    void resizeEvent(QResizeEvent *) override;

private:
    void refreshAll();
    QListWidget *m_sidebar;
    NavBar *m_tabs; // on a phone
    QStackedWidget *m_stack;
    DashboardPage *m_dashboard;
    TimePage *m_time;
    InvoicesPage *m_invoices;
    ClientsPage *m_clients;
    SettingsPage *m_settings;
};
