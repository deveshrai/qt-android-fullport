# Barista Widgets

The touch panel of an espresso machine: pick a drink, choose size, strength, milk, temperature,
sugar and an extra shot, and press *Brew*. The beans grind, each layer pours in turn, and the
finished cup steams until it cools. Water and beans run down; *Refill* fills them.

The Qt Widgets twin of the Qt Quick sample [Barista](../Barista): the same app and the same design, made
with widgets, layouts and `QPainter`. [How they compare](https://github.com/deveshrai/qt-android-fullport/blob/main/docs/WIDGETS-TWINS.md).

    BaristaWidgets --drink Mocha --size large --brew

## Any screen size

Wide: the machine beside the menu and options. Narrow: everything in one column that scrolls. Sizes follow the font, not pixels.

## Opening it

Open `CMakeLists.txt` or `BaristaWidgets.pro`: the same files, whichever you prefer. Made with Qt Creator's
*Qt Widgets Application* template: `main.cpp`, and `mainwindow.h`, `.cpp` and `.ui` for the window.
Open the `.ui` files in Qt Designer to change a layout.

## How it's made

| File | What's in it |
|---|---|
| `mainwindow.ui` | the panel in Qt Designer; *Machine*, *Segmented*, *Switch* and *Card* are promoted widgets |
| `coffee.cpp` | the menu, recipes, colors, prices (`Coffee.qml` in the Qt Quick twin) |
| `cup.cpp` | paints a cup and its layers with `QPainter`; the menu and the machine both use it |
| `machine.cpp` | the machine: one widget that paints its state |
| `drinktile.cpp` | a drink on the menu, a `QAbstractButton` |
| `mainwindow.cpp` | brewing (a `QTimer`), and the layout for wide and narrow windows |
| `kit.cpp` | what the Widgets twins share: a flat look, sizes, cards, the navigation, scrolling by finger |

## License

MIT or Apache-2.0, as you like: see `LICENSE.txt`.
