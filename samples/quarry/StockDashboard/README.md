# Stock Dashboard

The [Stock Viewer](../StockViewer) again, redesigned in Qt Quick: dark, with rounded cards, a
watchlist with live prices (Apple, Microsoft, NVIDIA, Alphabet, Amazon, Meta, Tesla, the
S&P 500), a filled price chart over 1M to 5Y, stat tiles, the company card with its links,
and the history. Search any ticker. A port of PeroxIDE's
[stock-dashboard](https://github.com/deveshrai/perox-tools/tree/main/examples/stock-dashboard).

The data comes from `stockdata.cpp` (Qt Network; Yahoo Finance and SEC EDGAR, no key),
registered for QML as `Stocks.StockData`. The watchlist refreshes every minute.

    appStockDashboard NVDA    # start on a ticker

Wide: the watchlist is a sidebar. Narrow (a phone): it becomes a strip of chips under the
search, and the cards stack.

There is a Qt Widgets version of the same app: [StockDashboardWidgets](../StockDashboardWidgets).

## License

MIT or Apache-2.0, as you like: see `LICENSE.txt`.
