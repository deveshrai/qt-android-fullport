# Weather Widgets

The weather for your places, in a dark design whose sky follows the weather: now, the next 24
hours and the week; warnings; an animated precipitation radar; airport reports; and today
against the same date in the last 20 years. No service needs a key; the last forecast is kept,
so the app opens with it.

The Qt Widgets twin of the Qt Quick sample [Weather](../Weather): the same app and the same design, made
with widgets, layouts and `QPainter`. [How they compare](https://github.com/deveshrai/qt-android-fullport/blob/main/docs/WIDGETS-TWINS.md).

    WeatherWidgets --page radar

## Any screen size

Wide: the places at the side. Narrow: the places are a page of their own, and the tabs scroll
sideways. Sizes follow the font, not pixels.

## Opening it

Open `CMakeLists.txt` or `WeatherWidgets.pro`: the same files, whichever you prefer. Made with Qt Creator's
*Qt Widgets Application* template: `main.cpp`, and `mainwindow.h`, `.cpp` and `.ui` for the window.
Open the `.ui` files in Qt Designer to change a layout.

## How it's made

| File | What's in it |
|---|---|
| `wx.cpp` | words, icons, units, the summary sentence and the warnings |
| `service.cpp` | the places, the saved forecasts, and every request (`QNetworkAccessManager` with a disk cache) |
| `charts.cpp` | the painted parts: lines, hours, the week's and the years' ranges |
| `radarpage.cpp` | a map of tiles with the radar over it, painted by one widget |
| `overviewpage.cpp`, `alertspage.cpp`, `airportspage.cpp`, `historypage.cpp`, `placespane.cpp` | the other pages |
| `settings.ui` | the settings, in Qt Designer |
| `kit.cpp` | what the Widgets twins share: a flat look, sizes, cards, the navigation, scrolling by finger |

## License

MIT or Apache-2.0, as you like: see `LICENSE.txt`.
