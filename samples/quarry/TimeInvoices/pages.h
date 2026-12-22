// The five pages. Each shows the database as it is on refresh(), says changed() after it
// writes, and lays itself out for its width (in font heights) on resize.
#pragma once
#include <QDate>
#include <QWidget>

class BarChart;
class Card;
class Pill;
class QCheckBox;
class QComboBox;
class QDateEdit;
class QGridLayout;
class QLabel;
class QLineEdit;
class QPlainTextEdit;
class QPushButton;
class QSplitter;
class QStackedWidget;
class QTableWidget;
class QTimer;
class QTreeWidget;
class QTreeWidgetItem;
class StatTile;

class DashboardPage : public QWidget
{
    Q_OBJECT
public:
    explicit DashboardPage(QWidget *parent = nullptr);
    void refresh();
signals:
    void openInvoice(qint64 id);
    void showTime();
protected:
    void resizeEvent(QResizeEvent *) override;
private:
    void relayout();
    StatTile *m_hours, *m_unbilled, *m_outstanding, *m_paid;
    BarChart *m_chart;
    Card *m_chartCard, *m_waiting, *m_latest;
    QTreeWidget *m_waitingList, *m_latestList;
    QGridLayout *m_tiles, *m_lower;
    int m_columns = 0;
};

class TimePage : public QWidget
{
    Q_OBJECT
public:
    explicit TimePage(QWidget *parent = nullptr);
    void refresh();
signals:
    void changed();
protected:
    void resizeEvent(QResizeEvent *) override;
private:
    void startStop();
    void tick();
    void edit(QTreeWidgetItem *item);
    QComboBox *m_project;
    QLineEdit *m_note;
    QPushButton *m_start;
    QLabel *m_elapsed, *m_week, *m_total;
    QTreeWidget *m_list;
    QTimer *m_clock;
    QDate m_monday;
    bool m_narrow = false;
};

class InvoicesPage : public QWidget
{
    Q_OBJECT
public:
    explicit InvoicesPage(QWidget *parent = nullptr);
    void refresh();
    void open(qint64 id);
signals:
    void changed();
protected:
    void resizeEvent(QResizeEvent *) override;
private:
    void relayout();
    void load();          // the selected invoice into the editor
    void saveSoon();
    void save();
    void showTotals();
    void newInvoice();
    void setStatus(const QString &status);
    void savePdf();
    void print();
    void email();
    void remove();
    qint64 m_id = 0;
    bool m_loading = false, m_narrow = false;
    QComboBox *m_filter;
    QTreeWidget *m_list;
    QWidget *m_listPane, *m_editor, *m_empty;
    QSplitter *m_split;
    QStackedWidget *m_stack;
    QPushButton *m_back;
    QLabel *m_title, *m_client, *m_totals, *m_lockNote;
    Pill *m_pill;
    QLineEdit *m_tax, *m_discount;
    QDateEdit *m_issued, *m_due;
    QTableWidget *m_lines;
    QPlainTextEdit *m_notes;
    QPushButton *m_addLine, *m_removeLine, *m_sent, *m_paid, *m_draft, *m_pdf, *m_print, *m_email, *m_delete;
    QTimer *m_saveTimer;
};

class ClientsPage : public QWidget
{
    Q_OBJECT
public:
    explicit ClientsPage(QWidget *parent = nullptr);
    void refresh();
signals:
    void changed();
private:
    void edit(QTreeWidgetItem *item);
    void remove();
    QTreeWidget *m_tree;
    QCheckBox *m_archived;
};

class SettingsPage : public QWidget
{
    Q_OBJECT
public:
    explicit SettingsPage(QWidget *parent = nullptr);
    void refresh();
signals:
    void changed();
private:
    void exportCsv(bool time);
    void backup();
    QLineEdit *m_name, *m_email, *m_format, *m_rate, *m_tax, *m_goal;
    QPlainTextEdit *m_address, *m_notes;
    QComboBox *m_currency;
    class QSpinBox *m_terms, *m_next;
    QLabel *m_logo;
    QPushButton *m_delete;
    int m_deletePresses = 0;
};

// Pages scroll by finger on a touch screen (Qt Widgets doesn't by itself).
void touchScroll(class QAbstractScrollArea *area);
QWidget *pageTitle(const QString &text, QWidget *right = nullptr);
