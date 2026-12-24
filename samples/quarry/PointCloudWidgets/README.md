# Point Cloud Studio (Qt Widgets)

Turn a 3D scan's points into a mesh you can 3D print. Opens PLY, XYZ, CSV, PTS, PCD, LAS and OBJ,
or makes a sample scan; cleans stray points; builds a watertight surface or a terrain; saves STL,
OBJ and PLY.

The Qt Widgets twin of the Qt Quick sample [Point Cloud Studio](../PointCloud): the same app and the same design, made
with widgets, layouts and `QPainter`. [How they compare](https://github.com/deveshrai/qt-android-fullport/blob/main/docs/WIDGETS-TWINS.md).

    PointCloudWidgets --sample 0 --mesh

## Any screen size

Wide: the steps at the left, the 3D view, the readings at the right. A little narrower, the readings move under the steps. On a phone: the view on top, the steps in tabs below it. Sizes follow the font, not pixels.

## Opening it

Open `CMakeLists.txt` or `PointCloudWidgets.pro`: the same files, whichever you prefer. Made with Qt Creator's
*Qt Widgets Application* template: `main.cpp`, and `mainwindow.h`, `.cpp` and `.ui` for the window.
Open the `.ui` files in Qt Designer to change a layout.

## How it's made

| File | What's in it |
|---|---|
| `mainwindow.ui` | the whole window |
| `scan.cpp` | the app's state: the points, the mesh, and the work on other threads with its progress |
| `process.cpp` | cleaning, normals, surfaces, terrain, smoothing |
| `fileio.cpp` | the file formats |
| `samples.cpp` | the sample scans |
| `scene.cpp` | the 3D scene and its camera, drawn with QRhi (Metal, Vulkan, Direct3D or OpenGL ES); the Qt Quick twin has the same file |
| `scenewidget.cpp` | shows it as a widget, a `QRhiWidget`: drag to turn, pinch to zoom, right-drag to slide |
| `shaders/` | its shaders, and the `.qsb` files made from them with Qt's `qsb` tool (qmake has no step for that) |
| `settingslider.cpp` | a setting: label, number and slider. In the form, its label, range and step are dynamic properties |
| `readouts.cpp` | a list of readings |
| `kit.cpp` | what the Widgets twins share: a flat look, sizes that follow the font, cards, the navigation, scrolling by finger |

## License

MIT or Apache-2.0, as you like: see `LICENSE.txt`.
