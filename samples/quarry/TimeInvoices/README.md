# Time & Invoices

Track time against clients' projects, turn it into invoices, send them as PDFs, and see
what's unbilled, outstanding and paid. A Qt Widgets port of PeroxIDE's
[time-invoices](https://github.com/deveshrai/perox-tools/tree/main/examples/time-invoices),
built and run with Quarry on Android; the same source builds with desktop Qt (CMake).

- **Dashboard**: hours this week against a goal, unbilled time, what's outstanding (and
  overdue), what's been paid this year, payments by month, the invoices waiting for payment
  and the latest time.
- **Time**: a timer (pick the project, say what you're doing, start; it keeps running when
  the app closes) and the week's time grouped by day. Add or edit time in a sheet: `1:30`,
  `1.5`, `90m` and `1h 30m` all work.
- **Invoices**: *New invoice* gathers a client's unbilled time for a period into a draft, a
  line per project at its rate (the project's own, or the client's). Edit lines, tax,
  discount, dates and notes (saved as you type), then *Mark as sent* and *Mark as paid*.
  Sent invoices past their due date show as overdue. Invoiced time isn't billed twice;
  deleting an invoice frees it.
- **PDF, print, email**: *Save PDF* writes a real PDF with `QPdfWriter` (selectable text,
  your logo, page numbers when it runs long; Letter for USD and CAD, A4 otherwise). *Print*
  uses Qt's print dialog where there is one (not on Android). *Email* writes the PDF and opens
  your mail program with the message.
- **Clients and projects**: contact, address, currency, rate, terms and tax per client;
  projects with their own rate and an hours budget. An invoiced client is archived instead
  of deleted.
- **Settings**: your business and logo, the invoice number format (`{year}`, `{n}`),
  defaults, weekly goal; export time or invoices as CSV, back up the database, delete
  everything (press twice), load the sample data.

The data is SQLite in the app's data folder. The first start loads sample data: three
clients, three months of time and invoices in every state.

```sh
TimeInvoices --page invoices                        # open on a page
TimeInvoices --invoice INV-2026-004                 # open an invoice
TimeInvoices --save-pdf INV-2026-004 invoice.pdf    # write it as a PDF and quit
```

## Any screen size

Wide: a dark sidebar, the invoice list beside the invoice. Narrow (a phone): tabs along the
bottom, the list or the invoice, tiles two by two, action buttons wrapping. Sizes follow
the font, so it works with Android's large text.

## License

MIT or Apache-2.0, as you like: see `LICENSE.txt`.
