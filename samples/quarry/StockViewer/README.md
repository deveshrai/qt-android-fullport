# Stock Viewer

Type a ticker (`AAPL`, `MSFT`, `^GSPC`…) and see its quote (price, the day's change, day and
52-week ranges, volume), a chart of closing prices over 1 month to 5 years, the daily (or
weekly) history, newest first, and the company as SEC EDGAR knows it (sector, industry,
address, incorporation, fiscal year end, the latest annual report), with links to Yahoo
Finance, the SEC filings, the annual report and the website (greyed out when there's nowhere
to go). A Qt Widgets port of PeroxIDE's
[stock-viewer](https://github.com/deveshrai/perox-tools/tree/main/examples/stock-viewer).

No API key: Yahoo Finance's chart and search APIs and SEC EDGAR. `stockdata.cpp` fetches
with Qt Network and gives plain maps; the same file is in the Qt Quick
[Stock Dashboard](../StockDashboard).

    StockViewer MSFT      # start on a ticker

Wide: the chart beside the day's numbers and the company, the history under them. Narrow:
everything in one column, and the history drops High and Low.

## License

MIT or Apache-2.0, as you like: see `LICENSE.txt`.
