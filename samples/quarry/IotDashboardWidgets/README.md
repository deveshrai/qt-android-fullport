# IoT Dashboard Widgets

A dashboard for the sensors and switches behind an MQTT broker: tiles with values and their
history, gauges, switches, sliders and text; alerts when a reading passes a limit; an explorer
of every topic; and a demo home, so that everything works without a broker.

The Qt Widgets twin of the Qt Quick sample [IotDashboard](../IotDashboard): the same app and the same design, made
with widgets, layouts and `QPainter`. [How they compare](https://github.com/deveshrai/qt-android-fullport/blob/main/docs/WIDGETS-TWINS.md).

    IotDashboardWidgets --page explorer
    IotDashboardWidgets --broker test.mosquitto.org --topics "home/#"

## Any screen size

Wide: a navigation rail, tiles in as many columns as fit. Narrow: a bar along the bottom, one
column, and the explorer shows the list or a topic. Sizes follow the font, not pixels.

## Opening it

Open `CMakeLists.txt` or `IotDashboardWidgets.pro`: the same files, whichever you prefer. Made with Qt Creator's
*Qt Widgets Application* template: `main.cpp`, and `mainwindow.h`, `.cpp` and `.ui` for the window.
Open the `.ui` files in Qt Designer to change a layout.

## How it's made

| File | What's in it |
|---|---|
| `hub.cpp`, `mqttclient.cpp`, `demohome.cpp` | tiles and alerts, a small MQTT 3.1.1 client, the simulated house (the Qt Quick twin's, without its QML macros) |
| `tileview.cpp` | a tile; its widgets stay and show each new reading |
| `tiledialog.cpp`, `tile.ui`, `swatches.cpp` | a tile's settings; *Swatches*, the color picker, is a promoted widget |
| `explorerpage.cpp` | the topics: a `QListView` with its own model and delegate |
| `dashboardpage.cpp`, `alertspage.cpp`, `settingspage.cpp`, `settings.ui` | the other pages |
| `kit.cpp` | what the Widgets twins share: a flat look, sizes, cards, the navigation, scrolling by finger |

## License

MIT or Apache-2.0, as you like: see `LICENSE.txt`.
