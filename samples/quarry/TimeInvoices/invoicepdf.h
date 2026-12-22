// An invoice on paper: the business and the client, the lines (over as many pages as they
// need), the totals and the notes. The same drawing makes the PDF and the printout.
#pragma once
#include <QString>

class QPagedPaintDevice;

namespace InvoicePdf {
void render(qint64 invoiceId, QPagedPaintDevice *device);
QString save(qint64 invoiceId, const QString &file); // "" or what went wrong
QString fileName(qint64 invoiceId);                    // "Invoice INV-2026-004.pdf"
bool letterPaper(const QString &currency);             // Letter for USD and CAD, A4 otherwise
}
