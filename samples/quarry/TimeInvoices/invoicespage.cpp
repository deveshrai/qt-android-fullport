// Invoices: the list and the one you're working on (side by side when there's room, one at a
// time on a phone). Drafts are edited in place and saved as you go; sent and paid invoices
// only change status. Save PDF, print or email any of them.
#include "pages.h"

#include "dialogs.h"
#include "invoicepdf.h"
#include "money.h"
#include "store.h"
#include "widgets.h"

#include <QComboBox>
#include <QDateEdit>
#include <QDesktopServices>
#include <QDir>
#include <QFileDialog>
#include <QFormLayout>
#include <QGridLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QLocale>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QScrollArea>
#include <QSplitter>
#include <QStackedWidget>
#include <QStandardPaths>
#include <QTableWidget>
#include <QTimer>
#include <QTreeWidget>
#include <QUrl>
#include <QUrlQuery>
#include <QVBoxLayout>

#include <QtPrintSupport/qtprintsupportglobal.h>
// Printing where there's a print dialog with printers behind it (not Android: share the PDF).
#if QT_CONFIG(printdialog) && !defined(Q_OS_ANDROID)
#define HAVE_PRINTING 1
#include <QPrintDialog>
#include <QPrinter>
#endif

InvoicesPage::InvoicesPage(QWidget *parent)
    : QWidget(parent)
{
    const int e = em(this);

    // The list.
    m_listPane = new QWidget;
    auto listCol = new QVBoxLayout(m_listPane);
    listCol->setContentsMargins(e, e, e * 0.5, e);
    auto create = new QPushButton(tr("New invoice"));
    create->setObjectName(QStringLiteral("primary"));
    listCol->addWidget(pageTitle(tr("Invoices"), create));
    m_filter = new QComboBox;
    m_filter->addItems({tr("All"), tr("Drafts"), tr("Sent"), tr("Overdue"), tr("Paid")});
    listCol->addWidget(m_filter);
    m_list = new QTreeWidget;
    m_list->setColumnCount(4);
    m_list->setHeaderLabels({tr("Invoice"), tr("Issued"), tr("Total"), tr("Status")});
    m_list->setRootIsDecorated(false);
    m_list->header()->setStretchLastSection(false);
    m_list->header()->setSectionResizeMode(0, QHeaderView::Stretch);
    for (int c = 1; c < 4; ++c)
        m_list->header()->setSectionResizeMode(c, QHeaderView::ResizeToContents);
    touchScroll(m_list);
    m_list->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    listCol->addWidget(m_list, 1);

    // The editor.
    m_editor = new QWidget;
    auto scroll = new QScrollArea;
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    touchScroll(scroll);
    auto inner = new QWidget;
    scroll->setWidget(inner);
    auto edCol = new QVBoxLayout(inner);
    edCol->setContentsMargins(e * 0.5, e, e, e);
    edCol->setSpacing(e * 0.7);
    auto outerEd = new QVBoxLayout(m_editor);
    outerEd->setContentsMargins(0, 0, 0, 0);
    outerEd->addWidget(scroll);

    m_back = new QPushButton(QStringLiteral("‹ ") + tr("Invoices"));
    m_back->setObjectName(QStringLiteral("flat"));
    edCol->addWidget(m_back, 0, Qt::AlignLeft);
    auto head = new QHBoxLayout;
    m_title = new QLabel;
    m_title->setObjectName(QStringLiteral("pageTitle"));
    m_pill = new Pill;
    head->addWidget(m_title);
    head->addWidget(m_pill);
    head->addStretch();
    edCol->addLayout(head);
    m_client = new QLabel;
    m_client->setObjectName(QStringLiteral("muted"));
    m_client->setWordWrap(true);
    edCol->addWidget(m_client);

    // Actions, wrapping onto rows as the width allows (a grid relaid on resize).
    m_sent = new QPushButton(tr("Mark as sent"));
    m_paid = new QPushButton(tr("Mark as paid"));
    m_draft = new QPushButton(tr("Back to draft"));
    m_pdf = new QPushButton(tr("Save PDF"));
    m_print = new QPushButton(tr("Print"));
    m_email = new QPushButton(tr("Email"));
    m_delete = new QPushButton(tr("Delete"));
    m_delete->setObjectName(QStringLiteral("danger"));
    m_sent->setObjectName(QStringLiteral("primary"));
    m_paid->setObjectName(QStringLiteral("primary"));
#ifndef HAVE_PRINTING
    m_print->hide();
#endif
    auto actions = new QWidget;
    actions->setObjectName(QStringLiteral("actions"));
    new QGridLayout(actions);
    actions->layout()->setContentsMargins(0, 0, 0, 0);
    edCol->addWidget(actions);

    m_lockNote = new QLabel;
    m_lockNote->setObjectName(QStringLiteral("muted"));
    m_lockNote->setWordWrap(true);
    edCol->addWidget(m_lockNote);

    auto details = new Card(tr("Details"));
    auto form = new QFormLayout;
    setupForm(form);
    m_issued = new QDateEdit;
    m_due = new QDateEdit;
    for (QDateEdit *d : {m_issued, m_due}) {
        d->setCalendarPopup(true);
        d->setDisplayFormat(QStringLiteral("d MMM yyyy"));
    }
    m_tax = new QLineEdit;
    m_discount = new QLineEdit;
    form->addRow(tr("Issued"), m_issued);
    form->addRow(tr("Due"), m_due);
    form->addRow(tr("Tax %"), m_tax);
    form->addRow(tr("Discount %"), m_discount);
    details->body()->addLayout(form);
    edCol->addWidget(details);

    auto linesCard = new Card(tr("Lines"));
    m_lines = new QTableWidget(0, 4);
    m_lines->setHorizontalHeaderLabels({tr("Description"), tr("Qty"), tr("Rate"), tr("Amount")});
    m_lines->verticalHeader()->hide();
    m_lines->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    for (int c = 1; c < 4; ++c)
        m_lines->horizontalHeader()->setSectionResizeMode(c, QHeaderView::ResizeToContents);
    m_lines->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    m_lines->setWordWrap(true);
    linesCard->body()->addWidget(m_lines);
    auto lineButtons = new QHBoxLayout;
    m_addLine = new QPushButton(tr("Add line"));
    m_removeLine = new QPushButton(tr("Remove line"));
    lineButtons->addWidget(m_addLine);
    lineButtons->addWidget(m_removeLine);
    lineButtons->addStretch();
    linesCard->body()->addLayout(lineButtons);
    m_totals = new QLabel;
    m_totals->setAlignment(Qt::AlignRight);
    m_totals->setTextFormat(Qt::RichText);
    linesCard->body()->addWidget(m_totals);
    edCol->addWidget(linesCard);

    auto notesCard = new Card(tr("Notes"));
    m_notes = new QPlainTextEdit;
    m_notes->setFixedHeight(e * 4.5);
    m_notes->setTabChangesFocus(true);
    notesCard->body()->addWidget(m_notes);
    edCol->addWidget(notesCard);
    edCol->addStretch(1);

    m_empty = new QLabel(tr("Pick an invoice, or make one from unbilled time with New invoice."));
    static_cast<QLabel *>(m_empty)->setAlignment(Qt::AlignCenter);
    static_cast<QLabel *>(m_empty)->setWordWrap(true);
    m_empty->setObjectName(QStringLiteral("muted"));

    m_split = new QSplitter;
    m_split->setChildrenCollapsible(false);
    m_stack = new QStackedWidget;
    auto outer = new QVBoxLayout(this);
    outer->setContentsMargins(0, 0, 0, 0);
    outer->addWidget(m_split);
    m_split->addWidget(m_listPane);
    m_split->addWidget(m_stack);
    m_stack->addWidget(m_empty);
    m_stack->addWidget(m_editor);

    m_saveTimer = new QTimer(this);
    m_saveTimer->setSingleShot(true);
    m_saveTimer->setInterval(400);
    connect(m_saveTimer, &QTimer::timeout, this, &InvoicesPage::save);
    connect(create, &QPushButton::clicked, this, &InvoicesPage::newInvoice);
    connect(m_filter, &QComboBox::currentIndexChanged, this, &InvoicesPage::refresh);
    connect(m_list, &QTreeWidget::itemClicked, this, [this](QTreeWidgetItem *item) { open(item->data(0, Qt::UserRole).toLongLong()); });
    connect(m_back, &QPushButton::clicked, this, [this] { m_id = 0; relayout(); refresh(); });
    for (QDateEdit *d : {m_issued, m_due})
        connect(d, &QDateEdit::dateChanged, this, &InvoicesPage::saveSoon);
    for (QLineEdit *l : {m_tax, m_discount})
        connect(l, &QLineEdit::textChanged, this, &InvoicesPage::saveSoon);
    connect(m_notes, &QPlainTextEdit::textChanged, this, &InvoicesPage::saveSoon);
    connect(m_lines, &QTableWidget::itemChanged, this, &InvoicesPage::saveSoon);
    connect(m_addLine, &QPushButton::clicked, this, [this] {
        m_loading = true;
        const int r = m_lines->rowCount();
        m_lines->insertRow(r);
        const QString rate = QString::number(Store::client(Store::invoice(m_id).clientId).rate / 100.0, 'f', 2);
        const QStringList cells{QString(), QStringLiteral("1"), rate, QString()};
        for (int c = 0; c < 4; ++c)
            m_lines->setItem(r, c, new QTableWidgetItem(cells[c]));
        m_lines->item(r, 3)->setFlags(Qt::ItemIsEnabled);
        m_loading = false;
        m_lines->editItem(m_lines->item(r, 0));
        saveSoon();
    });
    connect(m_removeLine, &QPushButton::clicked, this, [this] {
        if (m_lines->currentRow() >= 0) {
            m_lines->removeRow(m_lines->currentRow());
            saveSoon();
        }
    });
    connect(m_sent, &QPushButton::clicked, this, [this] { setStatus(QStringLiteral("sent")); });
    connect(m_paid, &QPushButton::clicked, this, [this] { setStatus(QStringLiteral("paid")); });
    connect(m_draft, &QPushButton::clicked, this, [this] {
        setStatus(Store::invoice(m_id).status == u"paid" ? QStringLiteral("sent") : QStringLiteral("draft"));
    });
    connect(m_pdf, &QPushButton::clicked, this, &InvoicesPage::savePdf);
    connect(m_print, &QPushButton::clicked, this, &InvoicesPage::print);
    connect(m_email, &QPushButton::clicked, this, &InvoicesPage::email);
    connect(m_delete, &QPushButton::clicked, this, &InvoicesPage::remove);
}

void InvoicesPage::resizeEvent(QResizeEvent *)
{
    relayout();
}

void InvoicesPage::relayout()
{
    m_narrow = width() < 52 * em(this);
    // Phone: the list or the invoice. Wide: both, side by side.
    m_listPane->setVisible(!m_narrow || !m_id);
    m_stack->setVisible(!m_narrow || m_id);
    m_back->setVisible(m_narrow);
    m_list->setColumnHidden(1, m_narrow);
    if (!m_narrow && m_split->sizes().value(0) < em(this) * 10)
        m_split->setSizes({width() * 2 / 5, width() * 3 / 5});

    // Actions: as many columns as fit.
    auto grid = static_cast<QGridLayout *>(m_editor->findChild<QWidget *>(QStringLiteral("actions"))->layout());
    const QList<QPushButton *> buttons{m_sent, m_paid, m_draft, m_pdf, m_print, m_email, m_delete};
    const int editorWidth = m_narrow ? width() : width() * 3 / 5;
    const int columns = std::max(2, std::min(4, editorWidth / (em(this) * 8)));
    for (QPushButton *b : buttons)
        grid->removeWidget(b);
    int i = 0;
    for (QPushButton *b : buttons) {
        // Skip only what load() hid; new buttons count as hidden until first shown.
        if (b->isHidden() && b->testAttribute(Qt::WA_WState_ExplicitShowHide))
            continue;
        grid->addWidget(b, i / columns, i % columns);
        ++i;
    }
}

void InvoicesPage::refresh()
{
    const int filter = m_filter->currentIndex();
    const QLocale en(QLocale::English);
    m_list->clear();
    QTreeWidgetItem *selected = nullptr;
    for (const Invoice &i : Store::invoices()) {
        const QString status = i.statusText();
        if ((filter == 1 && i.status != u"draft") || (filter == 2 && i.status != u"sent") || (filter == 3 && !i.overdue())
            || (filter == 4 && i.status != u"paid"))
            continue;
        auto item = new QTreeWidgetItem(m_list, {i.number + QStringLiteral("\n") + Store::client(i.clientId).name,
                                                 en.toString(i.issued, QStringLiteral("d MMM yyyy")),
                                                 Money::format(Store::totals(i.id).total, i.currency), status});
        item->setData(0, Qt::UserRole, i.id);
        item->setForeground(3, QColor(statusColor(status)));
        QFont f = item->font(3);
        f.setBold(true);
        item->setFont(3, f);
        if (i.id == m_id)
            selected = item;
    }
    m_list->setCurrentItem(selected);
    if (m_id && Store::invoice(m_id).id == 0)
        m_id = 0;
    m_stack->setCurrentWidget(m_id ? m_editor : m_empty);
    if (m_id)
        load();
    relayout();
}

void InvoicesPage::open(qint64 id)
{
    if (m_saveTimer->isActive())
        save();
    m_id = id;
    refresh();
}

void InvoicesPage::load()
{
    m_loading = true;
    const Invoice inv = Store::invoice(m_id);
    const Client c = Store::client(inv.clientId);
    const bool draft = inv.status == u"draft";
    const QLocale en(QLocale::English);
    m_title->setText(inv.number);
    m_pill->setStatus(inv.statusText());
    m_client->setText(c.name + (c.email.isEmpty() ? QString() : QStringLiteral(" · ") + c.email) + QStringLiteral(" · ") + inv.currency);
    m_issued->setDate(inv.issued);
    m_due->setDate(inv.due);
    m_tax->setText(Money::percent(inv.tax));
    m_discount->setText(Money::percent(inv.discount));
    m_notes->setPlainText(inv.notes);
    m_lines->setRowCount(0);
    for (const Line &l : Store::lines(m_id)) {
        const int r = m_lines->rowCount();
        m_lines->insertRow(r);
        const QStringList cells{l.description, en.toString(l.qty, 'g', 6), QString::number(l.price / 100.0, 'f', 2), Money::format(l.amount(), inv.currency)};
        for (int col = 0; col < 4; ++col) {
            auto cell = new QTableWidgetItem(cells[col]);
            if (col > 0)
                cell->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
            if (col == 3 || !draft)
                cell->setFlags(Qt::ItemIsEnabled);
            m_lines->setItem(r, col, cell);
        }
    }
    m_lines->resizeRowsToContents();
    int h = m_lines->horizontalHeader()->height() + 4;
    for (int r = 0; r < m_lines->rowCount(); ++r)
        h += m_lines->rowHeight(r);
    m_lines->setFixedHeight(std::max(h, em(this) * 4));

    for (QWidget *w : std::initializer_list<QWidget *>{m_issued, m_due, m_tax, m_discount, m_addLine, m_removeLine})
        w->setEnabled(draft);
    m_notes->setReadOnly(!draft);
    m_sent->setVisible(draft);
    m_paid->setVisible(inv.status == u"sent");
    m_draft->setVisible(!draft);
    m_draft->setText(inv.status == u"paid" ? tr("Mark as unpaid") : tr("Back to draft"));
    m_lockNote->setText(draft ? QString()
                              : inv.status == u"paid" ? tr("Paid on %1.").arg(en.toString(inv.paidOn, QStringLiteral("d MMMM yyyy")))
                                                      : tr("Sent: put it back to draft to change it."));
    m_lockNote->setVisible(!draft);
    m_loading = false;
    showTotals();
}

void InvoicesPage::showTotals()
{
    Invoice inv = Store::invoice(m_id);
    inv.tax = Money::parsePercent(m_tax->text());
    inv.discount = Money::parsePercent(m_discount->text());
    QList<Line> ls;
    for (int r = 0; r < m_lines->rowCount(); ++r) {
        Line l;
        l.qty = QLocale(QLocale::English).toDouble(m_lines->item(r, 1) ? m_lines->item(r, 1)->text().remove(QLatin1Char(',')) : QString());
        l.price = Money::parse(m_lines->item(r, 2) ? m_lines->item(r, 2)->text() : QString());
        ls << l;
        m_loading = true;
        if (m_lines->item(r, 3))
            m_lines->item(r, 3)->setText(Money::format(l.amount(), inv.currency));
        m_loading = false;
    }
    const Totals t = Store::totals(inv, ls);
    QString html = QStringLiteral("<table align=right cellspacing=4>");
    auto row = [&](const QString &label, const QString &value, bool strong = false) {
        html += QStringLiteral("<tr><td align=right style='color:#6b7280'>%1</td><td align=right>%2</td></tr>")
                    .arg(label, strong ? QStringLiteral("<b>%1</b>").arg(value) : value);
    };
    row(tr("Subtotal"), Money::format(t.subtotal, inv.currency));
    if (inv.discount)
        row(tr("Discount (%1%)").arg(Money::percent(inv.discount)), QStringLiteral("−") + Money::format(t.discount, inv.currency));
    if (inv.tax)
        row(tr("Tax (%1%)").arg(Money::percent(inv.tax)), Money::format(t.tax, inv.currency));
    row(tr("Total"), Money::format(t.total, inv.currency), true);
    m_totals->setText(html + QStringLiteral("</table>"));
}

void InvoicesPage::saveSoon()
{
    if (m_loading || !m_id)
        return;
    showTotals();
    m_saveTimer->start();
}

void InvoicesPage::save()
{
    m_saveTimer->stop();
    Invoice inv = Store::invoice(m_id);
    if (!inv.id || inv.status != u"draft")
        return;
    inv.issued = m_issued->date();
    inv.due = m_due->date();
    inv.tax = Money::parsePercent(m_tax->text());
    inv.discount = Money::parsePercent(m_discount->text());
    inv.notes = m_notes->toPlainText();
    QList<Line> ls;
    for (int r = 0; r < m_lines->rowCount(); ++r) {
        Line l;
        l.description = m_lines->item(r, 0) ? m_lines->item(r, 0)->text() : QString();
        l.qty = QLocale(QLocale::English).toDouble(m_lines->item(r, 1) ? m_lines->item(r, 1)->text().remove(QLatin1Char(',')) : QString());
        l.price = Money::parse(m_lines->item(r, 2) ? m_lines->item(r, 2)->text() : QString());
        ls << l;
    }
    Store::saveInvoice(inv, ls);
    emit changed();
}

void InvoicesPage::newInvoice()
{
    if (Store::clients().isEmpty()) {
        QMessageBox::information(this, tr("New invoice"), tr("Add a client first (Clients)."));
        return;
    }
    NewInvoiceDialog dialog(this);
    if (dialog.exec() != QDialog::Accepted)
        return;
    const qint64 id = Store::createInvoice(Store::client(dialog.clientId()), dialog.from(), dialog.to(), dialog.issued());
    if (id) {
        m_filter->setCurrentIndex(0);
        m_id = id;
        emit changed();
    }
}

void InvoicesPage::setStatus(const QString &status)
{
    if (m_saveTimer->isActive())
        save();
    Store::setStatus(m_id, status);
    emit changed();
}

void InvoicesPage::savePdf()
{
    if (m_saveTimer->isActive())
        save();
    const QString start = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation) + QLatin1Char('/') + InvoicePdf::fileName(m_id);
    const QString file = QFileDialog::getSaveFileName(this, tr("Save PDF"), start, tr("PDF (*.pdf)"));
    if (file.isEmpty())
        return;
    const QString error = InvoicePdf::save(m_id, file);
    if (!error.isEmpty())
        QMessageBox::warning(this, tr("Save PDF"), tr("Couldn't save the PDF: %1").arg(error));
}

void InvoicesPage::print()
{
#ifdef HAVE_PRINTING
    if (m_saveTimer->isActive())
        save();
    QPrinter printer(QPrinter::HighResolution);
    printer.setPageSize(QPageSize(InvoicePdf::letterPaper(Store::invoice(m_id).currency) ? QPageSize::Letter : QPageSize::A4));
    printer.setPageMargins(QMarginsF(42, 42, 42, 36), QPageLayout::Point);
    printer.setDocName(InvoicePdf::fileName(m_id));
    QPrintDialog dialog(&printer, this);
    if (dialog.exec() == QDialog::Accepted)
        InvoicePdf::render(m_id, &printer);
#endif
}

void InvoicesPage::email()
{
    if (m_saveTimer->isActive())
        save();
    // The PDF in the documents folder, then the mail program with the message written.
    const Invoice inv = Store::invoice(m_id);
    const Client c = Store::client(inv.clientId);
    const QString dir = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
    QDir().mkpath(dir);
    const QString file = dir + QLatin1Char('/') + InvoicePdf::fileName(m_id);
    const QString error = InvoicePdf::save(m_id, file);
    if (!error.isEmpty()) {
        QMessageBox::warning(this, tr("Email"), tr("Couldn't make the PDF: %1").arg(error));
        return;
    }
    const QString business = Store::setting(QStringLiteral("business_name"));
    const QString body = tr("Hello %1,\n\nPlease find attached invoice %2 for %3, due on %4.\n\nThank you,\n%5")
                             .arg(c.contact.isEmpty() ? c.name : c.contact.section(QLatin1Char(' '), 0, 0), inv.number,
                                  Money::format(Store::totals(m_id).total, inv.currency),
                                  QLocale(QLocale::English).toString(inv.due, QStringLiteral("d MMMM yyyy")), business);
    QUrl url(QStringLiteral("mailto:") + c.email);
    QUrlQuery q;
    q.addQueryItem(QStringLiteral("subject"), tr("Invoice %1 from %2").arg(inv.number, business));
    q.addQueryItem(QStringLiteral("body"), body);
    url.setQuery(q);
    QDesktopServices::openUrl(url);
#ifndef Q_OS_ANDROID
    QDesktopServices::openUrl(QUrl::fromLocalFile(dir));
#endif
    QMessageBox::information(this, tr("Email"), tr("The PDF to attach is %1").arg(QDir::toNativeSeparators(file)));
}

void InvoicesPage::remove()
{
    const Invoice inv = Store::invoice(m_id);
    if (QMessageBox::question(this, tr("Delete invoice"), tr("Delete %1? Its time becomes unbilled again.").arg(inv.number))
        != QMessageBox::Yes)
        return;
    m_saveTimer->stop();
    Store::removeInvoice(m_id);
    m_id = 0;
    emit changed();
}
