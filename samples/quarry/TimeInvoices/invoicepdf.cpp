#include "invoicepdf.h"

#include "money.h"
#include "store.h"

#include <QCoreApplication>
#include <QFile>
#include <QFontMetricsF>
#include <QImage>
#include <QLocale>
#include <QPagedPaintDevice>
#include <QPainter>
#include <QPdfWriter>

namespace InvoicePdf {

static QString tr(const char *s) { return QCoreApplication::translate("InvoicePdf", s); }

bool letterPaper(const QString &currency) { return currency == u"USD" || currency == u"CAD"; }

QString fileName(qint64 invoiceId)
{
    QString n = Store::invoice(invoiceId).number;
    n.replace(QLatin1Char('/'), QLatin1Char('-'));
    return tr("Invoice %1.pdf").arg(n);
}

void render(qint64 invoiceId, QPagedPaintDevice *device)
{
    const Invoice inv = Store::invoice(invoiceId);
    const Client client = Store::client(inv.clientId);
    const QList<Line> lines = Store::lines(invoiceId);
    const Totals t = Store::totals(inv, lines);
    const QLocale en(QLocale::English);
    auto date = [&](const QDate &d) { return en.toString(d, QStringLiteral("d MMMM yyyy")); };
    auto money = [&](qint64 c) { return Money::format(c, inv.currency); };

    QPainter p(device);
    p.setRenderHint(QPainter::Antialiasing);
    // Work in points: the device may be 300 dpi (PDF) or a printer's own resolution.
    p.scale(device->logicalDpiX() / 72.0, device->logicalDpiY() / 72.0);
    const QRectF page = device->pageLayout().paintRect(QPageLayout::Point).translated(
        -device->pageLayout().paintRect(QPageLayout::Point).topLeft());
    const QColor ink(0x11, 0x18, 0x27), muted(0x6b, 0x72, 0x80), rule(0xe5, 0xe7, 0xeb), accent(0x4f, 0x46, 0xe5);
    auto font = [](qreal px, bool bold = false) {
        QFont f;
        f.setPixelSize(int(px));
        f.setBold(bold);
        return f;
    };
    auto text = [&](const QRectF &r, const QString &s, const QFont &f, const QColor &c, int flags = Qt::AlignLeft | Qt::AlignTop) {
        p.setFont(f);
        p.setPen(c);
        p.drawText(r, flags | Qt::TextWordWrap, s);
    };
    auto height = [&](qreal w, const QString &s, const QFont &f) {
        return QFontMetricsF(f).boundingRect(QRectF(0, 0, w, 10000), Qt::TextWordWrap, s).height();
    };

    // Columns of the table.
    const qreal w = page.width();
    const qreal cQty = w * 0.56, cPrice = w * 0.68, cAmount = w * 0.83;
    const QFont body = font(10), small = font(8.5), bold = font(10, true);
    const qreal rowPad = 6, footer = 30;

    // The lines' heights, so the pages are known before drawing ("Page 1 of 2").
    QList<qreal> rowH;
    for (const Line &l : lines)
        rowH << height(cQty - 12, l.description, body) + 2 * rowPad;
    const qreal totalsH = 5 * 16 + 12 + (inv.notes.isEmpty() ? 0 : height(w, inv.notes, body) + 30);

    // First page: everything above the table.
    auto drawHeader = [&](bool draw) -> qreal {
        qreal y = 0;
        const QString business = Store::setting(QStringLiteral("business_name"));
        const QString from = Store::setting(QStringLiteral("business_address")) + QLatin1Char('\n') + Store::setting(QStringLiteral("business_email"));
        const QString logoFile = Store::setting(QStringLiteral("logo"));
        const QImage logo = logoFile.isEmpty() ? QImage() : QImage(logoFile);
        qreal right = 0;
        if (!logo.isNull()) {
            const QSizeF s = QSizeF(logo.size()).scaled(140, 56, Qt::KeepAspectRatio);
            if (draw)
                p.drawImage(QRectF(w - s.width(), 0, s.width(), s.height()), logo);
            right = s.height() + 10;
        }
        if (draw) {
            text(QRectF(0, 0, w * 0.55, 30), business, font(18, true), ink);
            text(QRectF(0, 26, w * 0.55, 80), from.trimmed(), small, muted);
            text(QRectF(w * 0.5, right, w * 0.5, 30), tr("INVOICE"), font(22, true), accent, Qt::AlignRight | Qt::AlignTop);
            QString meta = inv.number + QLatin1Char('\n') + tr("Issued %1").arg(date(inv.issued)) + QLatin1Char('\n') + tr("Due %1").arg(date(inv.due));
            if (inv.status == u"paid")
                meta += QLatin1Char('\n') + tr("Paid %1").arg(date(inv.paidOn));
            text(QRectF(w * 0.5, right + 30, w * 0.5, 70), meta, body, ink, Qt::AlignRight | Qt::AlignTop);
        }
        y = std::max<qreal>(110, right + 100);
        if (draw) {
            text(QRectF(0, y, w, 14), tr("BILL TO"), font(8, true), muted);
            QString to = client.name + QLatin1Char('\n');
            if (!client.contact.isEmpty())
                to += client.contact + QLatin1Char('\n');
            to += client.address + QLatin1Char('\n') + client.email;
            text(QRectF(0, y + 14, w * 0.6, 90), to.trimmed(), body, ink);
        }
        return y + 14 + height(w * 0.6, client.name + QStringLiteral("\n\n") + client.address + QStringLiteral("\n\n"), body) + 10;
    };
    auto drawTableHead = [&](qreal y) {
        p.fillRect(QRectF(0, y, w, 22), QColor(0xf3, 0xf4, 0xf6));
        text(QRectF(6, y + 5, cQty, 14), tr("Description"), font(8.5, true), muted);
        text(QRectF(cQty, y + 5, cPrice - cQty - 6, 14), tr("Hours / qty"), font(8.5, true), muted, Qt::AlignRight);
        text(QRectF(cPrice, y + 5, cAmount - cPrice - 6, 14), tr("Rate"), font(8.5, true), muted, Qt::AlignRight);
        text(QRectF(cAmount, y + 5, w - cAmount - 6, 14), tr("Amount"), font(8.5, true), muted, Qt::AlignRight);
        return y + 22;
    };

    // Lay out: which lines go on which page.
    const qreal headerH = drawHeader(false);
    QList<int> firstLineOfPage{0};
    qreal y = headerH + 22;
    for (int i = 0; i < lines.size(); ++i) {
        if (y + rowH[i] > page.height() - footer) {
            firstLineOfPage << i;
            y = 40 + 22;
        }
        y += rowH[i];
    }
    const bool totalsOnNewPage = y + totalsH > page.height() - footer;
    const int pages = firstLineOfPage.size() + (totalsOnNewPage ? 1 : 0);

    for (int pg = 0; pg < pages; ++pg) {
        if (pg > 0)
            device->newPage();
        y = pg == 0 ? drawHeader(true) : 0;
        if (pg > 0)
            text(QRectF(0, 0, w, 20), tr("%1 (continued)").arg(inv.number), font(10, true), muted), y = 40;
        if (pg < firstLineOfPage.size()) {
            y = drawTableHead(y);
            const int end = pg + 1 < firstLineOfPage.size() ? firstLineOfPage[pg + 1] : lines.size();
            for (int i = firstLineOfPage[pg]; i < end; ++i) {
                const Line &l = lines[i];
                text(QRectF(6, y + rowPad, cQty - 12, rowH[i]), l.description, body, ink);
                text(QRectF(cQty, y + rowPad, cPrice - cQty - 6, 14), en.toString(l.qty, 'g', 6), body, ink, Qt::AlignRight);
                text(QRectF(cPrice, y + rowPad, cAmount - cPrice - 6, 14), money(l.price), body, ink, Qt::AlignRight);
                text(QRectF(cAmount, y + rowPad, w - cAmount - 6, 14), money(l.amount()), body, ink, Qt::AlignRight);
                y += rowH[i];
                p.setPen(QPen(rule, 0.8));
                p.drawLine(QPointF(0, y), QPointF(w, y));
            }
        }
        if (pg == pages - 1) {
            // Totals, right-aligned, then the notes.
            y += 12;
            auto row = [&](const QString &label, const QString &value, bool strong = false) {
                text(QRectF(w * 0.5, y, cAmount - w * 0.5 - 6, 16), label, strong ? bold : body, strong ? ink : muted, Qt::AlignRight);
                text(QRectF(cAmount, y, w - cAmount - 6, 16), value, strong ? bold : body, ink, Qt::AlignRight);
                y += 16;
            };
            row(tr("Subtotal"), money(t.subtotal));
            if (inv.discount)
                row(tr("Discount (%1%)").arg(Money::percent(inv.discount)), QStringLiteral("−") + money(t.discount));
            if (inv.tax)
                row(tr("Tax (%1%)").arg(Money::percent(inv.tax)), money(t.tax));
            p.setPen(QPen(ink, 1));
            p.drawLine(QPointF(w * 0.6, y + 2), QPointF(w, y + 2));
            y += 6;
            row(tr("Total due (%1)").arg(inv.currency), money(inv.status == u"paid" ? 0 : t.total), true);
            if (inv.status == u"paid")
                row(tr("Paid"), money(t.total));
            if (!inv.notes.isEmpty()) {
                y += 20;
                text(QRectF(0, y, w, 14), tr("NOTES"), font(8, true), muted);
                text(QRectF(0, y + 14, w, page.height() - y), inv.notes, body, ink);
            }
        }
        text(QRectF(0, page.height() - 14, w, 14), tr("%1 · Page %2 of %3").arg(inv.number).arg(pg + 1).arg(pages), small, muted, Qt::AlignHCenter);
    }
}

QString save(qint64 invoiceId, const QString &file)
{
    QFile out(file);
    if (!out.open(QIODevice::WriteOnly | QIODevice::Truncate))
        return out.errorString();
    const Invoice inv = Store::invoice(invoiceId);
    QPdfWriter writer(&out);
    writer.setResolution(300);
    writer.setPageSize(QPageSize(letterPaper(inv.currency) ? QPageSize::Letter : QPageSize::A4));
    writer.setPageMargins(QMarginsF(42, 42, 42, 36), QPageLayout::Point);
    writer.setTitle(tr("Invoice %1").arg(inv.number));
    writer.setCreator(QStringLiteral("Time & Invoices"));
    render(invoiceId, &writer);
    return {};
}

} // namespace InvoicePdf
