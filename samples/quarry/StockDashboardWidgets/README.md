# Stock Dashboard (Qt Widgets)

A watchlist with live prices, and for the picked one a chart over 1 month to 5 years, the day's
figures, the company and the daily history. From Yahoo Finance and SEC EDGAR; no key needed.

The Qt Widgets twin of the Qt Quick sample [Stock Dashboard](../StockDashboard): the same app and the same design, made
with widgets, layouts and `QPainter`. [How they compare](https://github.com/deveshrai/qt-android-fullport/blob/main/docs/WIDGETS-TWINS.md).

## Any screen size

Wide: the watchlist at the side. Narrow: a strip of chips along the top, and everything in one column that scrolls. Sizes follow the font, not pixels.

## Opening it

Open `CMakeLists.txt` or `StockDashboardWidgets.pro`: the same files, whichever you prefer. Made with Qt Creator's
*Qt Widgets Application* template: `main.cpp`, and `mainwindow.h`, `.cpp` and `.ui` for the window.
Open the `.ui` files in Qt Designer to change a layout.

## How it's made

| File | What's in it |
|---|---|
| `mainwindow.ui` | the window |
| `watchlist.cpp` | the watchlist's model, and two delegates for it: rows, and chips for a phone |
| `pricechart.cpp` | the chart: one painted widget, with a crosshair that follows the pointer |
| `stockdata.cpp` | the requests, and the figures from their JSON |
| `kit.cpp` | what the Widgets twins share: a flat look, sizes that follow the font, cards, the navigation, scrolling by finger |

## License

MIT or Apache-2.0, as you like: see `LICENSE.txt`.
