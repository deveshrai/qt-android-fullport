# Graphing Calculator (Qt Widgets)

A scientific calculator, a 2D graph of up to three functions, and a 3D surface you turn with a
finger or the mouse. *Plot* sends the expression to the graph.

The Qt Widgets twin of the Qt Quick sample [Graphing Calculator](../GraphingCalculator): the same app and the same design, made
with widgets, layouts and `QPainter`. [How they compare](https://github.com/deveshrai/qt-android-fullport/blob/main/docs/WIDGETS-TWINS.md).

    GraphingCalculatorWidgets --calc "5!/(2π)"   --3d "x*y/5"

## Any screen size

Wide: the calculator beside the graph. Narrow: one at a time, picked at the top. Short windows leave out the history. Sizes follow the font, not pixels.

## Opening it

Open `CMakeLists.txt` or `GraphingCalculatorWidgets.pro`: the same files, whichever you prefer. Made with Qt Creator's
*Qt Widgets Application* template: `main.cpp`, and `mainwindow.h`, `.cpp` and `.ui` for the window.
Open the `.ui` files in Qt Designer to change a layout.

## How it's made

| File | What's in it |
|---|---|
| `mainwindow.ui` | the whole window: the keypad's keys carry their role (digit, function, operator), and a style sheet in `main.cpp` colors them by it |
| `calculator.cpp` | the keypad, evaluation, Ans and the history |
| `expr.cpp` | expressions: a parser into a tree, evaluated as often as a plot needs |
| `graph.cpp` | the 2D graph, painted with `QPainter`; `graphwidget.cpp` shows it |
| `surface.cpp` | the 3D surface: its mesh, the camera and the drawing with QRhi; the Qt Quick twin has the same file |
| `surfacewidget.cpp` | shows it as a widget, a `QRhiWidget` |
| `shaders/` | its shaders, and the `.qsb` files made from them with Qt's `qsb` tool (qmake has no step for that) |
| `tests/expr_test.cpp` | the parser's tests |
| `kit.cpp` | what the Widgets twins share: a flat look, sizes that follow the font, cards, the navigation, scrolling by finger |

## License

MIT or Apache-2.0, as you like: see `LICENSE.txt`.
