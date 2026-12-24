# Nozzle Designer (Qt Widgets)

A rocket engine's chamber and nozzle from a few numbers: propellant, pressure, thrust or throat,
altitude. Shows its profile, the model in 3D and the flow through it, with performance, sizes and
mass. Saves STL, STEP and CSV.

The Qt Widgets twin of the Qt Quick sample [Nozzle Designer](../NozzleDesigner): the same app and the same design, made
with widgets, layouts and `QPainter`. [How they compare](https://github.com/deveshrai/qt-android-fullport/blob/main/docs/WIDGETS-TWINS.md).

    NozzleDesignerWidgets --view 1 --cluster 3 --altitude 20

## Any screen size

Wide: the inputs at the left, the nozzle, the readings at the right. A little narrower, the readings move under the inputs. On a phone: the nozzle on top, the rest in tabs below it. Sizes follow the font, not pixels.

## Opening it

Open `CMakeLists.txt` or `NozzleDesignerWidgets.pro`: the same files, whichever you prefer. Made with Qt Creator's
*Qt Widgets Application* template: `main.cpp`, and `mainwindow.h`, `.cpp` and `.ui` for the window.
Open the `.ui` files in Qt Designer to change a layout.

## How it's made

| File | What's in it |
|---|---|
| `mainwindow.ui` | the whole window |
| `nozzle.cpp` | the physics: isentropic flow, the contour, the wall |
| `designer.cpp` | the app's state: inputs in, a design and its readings out |
| `solid.cpp` | the solid model, and STL and STEP files |
| `plots.cpp` | the profile and the flow, painted with `QPainter` |
| `scene.cpp` | the 3D scene and its camera, drawn with QRhi (Metal, Vulkan, Direct3D or OpenGL ES); the Qt Quick twin has the same file |
| `scenewidget.cpp` | shows it as a widget, a `QRhiWidget`: drag to turn, pinch to zoom, right-drag to slide |
| `shaders/` | its shaders, and the `.qsb` files made from them with Qt's `qsb` tool (qmake has no step for that) |
| `settingslider.cpp` | a setting: label, number and slider. In the form, its label, range and step are dynamic properties |
| `readouts.cpp` | a list of readings |
| `kit.cpp` | what the Widgets twins share: a flat look, sizes that follow the font, cards, the navigation, scrolling by finger |

## License

MIT or Apache-2.0, as you like: see `LICENSE.txt`.
