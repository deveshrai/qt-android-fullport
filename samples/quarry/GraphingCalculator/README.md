# Graphing Calculator (Qt Quick)

A port of PeroxIDE's
[graphing-calculator](https://github.com/deveshrai/perox-tools/tree/main/examples/graphing-calculator)
sample to Qt, built and run on an Android tablet with Quarry: a scientific calculator, a 2D
graph of up to three functions, and a 3D surface you turn with a finger or the mouse.

![The 3D surface](../../../docs/quarry-graphcalc-3d.png)

| File | What's in it |
|---|---|
| `Main.qml` | The window. The keypad is a `Key` per item of `keys`, a list of rows written in the file. Side by side on a tablet; on a phone, the calculator or the graph, picked at the top. Keys shrink to fit short windows. |
| `Key.qml`, `FnField.qml`, `Segmented.qml`, `Card.qml` | The parts: a key (its role picks its colours), a function field (red border when it doesn't parse), a row of pills, a rounded panel. |
| `expr.h/.cpp` | Expressions: tokenizer and recursive-descent parser into a tree, evaluated as often as a plot needs; result formatting. Plain C++17, the same grammar, errors and formatting as the original. |
| `calculator.h/.cpp` | `Calculator` (QML type): the keypad, evaluation, Ans, history. |
| `graph.h/.cpp`, `plotitem.h/.cpp` | The 2D graph, and `PlotItem` (QML type, `QQuickPaintedItem`) that shows it. It also checks the functions for the fields. Drag, scroll, pinch, double-click. |
| `surface.h/.cpp` | The 3D surface with QRhi (Metal, Vulkan, Direct3D or OpenGL ES, whichever the window uses): its mesh, colored by height, two lights that stay with the viewer, a box around it, and the camera. The mesh is rebuilt only when the function changes. Needs Qt 6.7+, `GuiPrivate` (QRhi) and Shader Tools. |
| `surfaceview.h/.cpp` | `SurfaceView` (QML type, `QQuickRhiItem`): shows it. Drag to turn, two fingers or right-drag to slide, scroll or pinch to zoom. Smooth edges wait until it stops moving, which keeps a large screen fluid. |
| `shaders/` | Its vertex and fragment shaders, compiled for every graphics API by `qt_add_shaders` (qsb). |
| `tests/expr_test.cpp` | The original's expression tests: `c++ -std=c++17 -I.. expr_test.cpp ../expr.cpp && ./a.out` |

Made in Quarry: File → New Project → Qt Quick Application (with Git), then these files;
built, deployed and run with Ctrl+R on a Galaxy Tab in DeX.

There is a Qt Widgets version of the same app: [GraphingCalculatorWidgets](../GraphingCalculatorWidgets).

## License

MIT or Apache-2.0, as you like: see `LICENSE.txt`.
