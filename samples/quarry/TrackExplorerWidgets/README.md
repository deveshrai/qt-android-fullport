# Track Explorer (Qt Widgets)

Your runs, rides and hikes from GPX and FIT files: the track on a map, colored by speed, heart
rate or height; splits and heart-rate zones; the height profile; and the ground around it in 3D.
Comes with four sample activities.

The Qt Widgets twin of the Qt Quick sample [Track Explorer](../TrackExplorer): the same app and the same design, made
with widgets, layouts and `QPainter`. [How they compare](https://github.com/deveshrai/qt-android-fullport/blob/main/docs/WIDGETS-TWINS.md).

    TrackExplorerWidgets --page 3d --cursor 0.3

## Any screen size

Wide: the activities at the side, the figures beside the map. Narrow: a page each, with a bar along the bottom. Sizes follow the font, not pixels.

## Opening it

Open `CMakeLists.txt` or `TrackExplorerWidgets.pro`: the same files, whichever you prefer. Made with Qt Creator's
*Qt Widgets Application* template: `main.cpp`, and `mainwindow.h`, `.cpp` and `.ui` for the window.
Open the `.ui` files in Qt Designer to change a layout.

## How it's made

| File | What's in it |
|---|---|
| `mainwindow.ui` | the window; `activitylist.ui`, `mappage.ui`, `terrainpage.ui` and `settingspage.ui` are its pages |
| `track.cpp` | reads GPX and FIT, and works out distance, climb, splits and zones |
| `library.cpp` | the activities, kept in the app's folder |
| `tiles.cpp` | map and height tiles, fetched once and kept |
| `mapview.cpp` | the map with the track, painted by one widget; drag and pinch |
| `profileview.cpp` | the height profile: drag along it to follow the track |
| `terrain.cpp` | the ground around a track, from height tiles, as a 3D scene |
| `scene.cpp` | the 3D scene and its camera, drawn with QRhi (Metal, Vulkan, Direct3D or OpenGL ES); the Qt Quick twin has the same file |
| `scenewidget.cpp` | shows it as a widget, a `QRhiWidget`: drag to turn, pinch to zoom, right-drag to slide |
| `shaders/` | its shaders, and the `.qsb` files made from them with Qt's `qsb` tool (qmake has no step for that) |
| `kit.cpp` | what the Widgets twins share: a flat look, sizes that follow the font, cards, the navigation, scrolling by finger |

## License

MIT or Apache-2.0, as you like: see `LICENSE.txt`.
