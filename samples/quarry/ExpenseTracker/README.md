# Expense Tracker

Personal finance by month, ported to Qt Widgets from the PeroxIDE sample of the same name
(github.com/deveshrai/perox-tools, `examples/expense-tracker`). Built and run with Quarry on
an Android tablet/foldable; the same source builds on desktop Qt.

![The dashboard](../../../docs/quarry-expensetracker-dashboard.png)

- **Dashboard**: the month's income, spending, net and savings rate against the month before;
  cash flow over six months; spending by category as a donut; the latest transactions;
  budgets with a forecast (the usual spending for the rest of the month, the average of the
  three months before, plus recurring payments still due). Double-click a budget to change it.
- **Transactions**: search by payee, note or tag; filter by type and category; add, edit or
  delete in a dialog with a date picker.
- **Recurring**: rent, pay and subscriptions repeat monthly and are posted when due (at start,
  or with *Post due now*); pause or remove them.
- **Reports**: the month's category breakdown with each category's 3-month average; export
  the month as CSV.
- **Settings**: load the sample year again, or delete everything (press twice: no dialog).

Data stays on the device in SQLite (`QStandardPaths::AppDataLocation`). The first start loads
a year of sample data, the same as the original's (same generator and seed).

## Any screen size

The layout follows the window width: below 760 px the sidebar becomes a row of tabs and
the dashboard stacks into one scrolling column; below 1100 px the stat tiles go two by two;
narrow screens drop the less important table columns. On Android, every scrolling view
scrolls with a finger (`QScroller`).

## How it's made

A qmake project (`ExpenseTracker.pro`): Qt Widgets + Qt SQL (the SQLite driver).

- `mainwindow.ui`, `transactiondialog.ui`: Qt Widgets Designer forms; the charts are promoted
  widgets (`FlowChart`, `DonutChart` from `charts.h`).
- `store.cpp`: the schema, queries, recurring rules, CSV export and the sample data.
- `money.cpp`: amounts as people read and type them.
- `charts.cpp`: the cash-flow bars and the donut, painted with QPainter.

## License

MIT or Apache-2.0, as you like: see `LICENSE.txt`.
