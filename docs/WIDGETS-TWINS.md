# Five apps, twice: Qt Quick and Qt Widgets

Five of Quarry's samples were written in Qt Quick (QML). Each now has a twin written in Qt Widgets
(C++), with the same features and the same design. This page says how the five twins are alike, how
they differ, how each was made, which parts are Qt's and which are ours.

| Qt Quick original | Qt Widgets twin | What it is |
|---|---|---|
| [Barista](../samples/quarry/Barista) | [BaristaWidgets](../samples/quarry/BaristaWidgets) | the touch panel of an espresso machine |
| [TeamKanban](../samples/quarry/TeamKanban) | [TeamKanbanWidgets](../samples/quarry/TeamKanbanWidgets) | boards of cards you drag between columns |
| [Weather](../samples/quarry/Weather) | [WeatherWidgets](../samples/quarry/WeatherWidgets) | forecasts, warnings, radar, airports, history |
| [Nutrition](../samples/quarry/Nutrition) | [NutritionWidgets](../samples/quarry/NutritionWidgets) | a food diary you write in plain words |
| [IotDashboard](../samples/quarry/IotDashboard) | [IotDashboardWidgets](../samples/quarry/IotDashboardWidgets) | live tiles for sensors behind an MQTT broker |

![Each app in Qt Quick on the left and in Qt Widgets on the right](widgets-twins.png)

## How the five are the same

All five twins are built the same way:

- **One project file for the Mac and for Android.** `CMakeLists.txt` asks for Qt Widgets (and Qt
  Network where needed). The same files build in Qt Creator on the Mac and in Quarry on the device.
- **The same helper, `kit.h` and `kit.cpp`.** About 1,300 lines, copied into each project so that
  each stands alone. It holds everything a phone app needs that Qt Widgets lacks.
- **Sizes follow the font.** `em()` is the height of a line of text, and every margin and size is a
  multiple of it. Nothing is a fixed number of pixels, because Android's text is larger than a
  desktop's.
- **Two layouts.** Above a certain width (40 to 44 `em`) the window has a rail or sidebar and
  several columns. Below it, a phone's layout: a bar along the bottom or tabs along the top, and one
  column. The same widgets move between the two.
- **Forms are Qt Designer files.** Anything with labels and fields is a `.ui` file, so it can be
  edited in Qt Creator's or Quarry's Design mode, and previewed in light and dark.
- **Fixed colors.** As in the originals, an app is always light or always dark, whatever the system.
- **The logic knows nothing of the interface.** It sends a signal when something changed, and the
  pages read it again.

## How the five differ

| | Barista | Team Kanban | Weather | Nutrition | IoT Dashboard |
|---|---|---|---|---|---|
| Look | light | light | dark | light | dark |
| Hardest part | painting and animation | dragging cards | network, maps, charts | understanding text, long pages | live data |
| Main Qt tool | `QPainter`, `QTimer` | `QListView` with a delegate | `QNetworkAccessManager`, `QPainter` | `QTableView`, forms | widgets updated in place |
| Navigation | none, one page | rail or bottom bar | tabs, and a sidebar of places | rail or bottom bar | rail or bottom bar |
| Data | none | JSON files in a folder | web services, saved with `QSettings` | a JSON diary | MQTT or a simulated house |
| Designer forms | 1 | 4 | 1 | 2 | 2 |
| Logic taken from the original | none: rewritten from JavaScript | `store` | none: rewritten from JavaScript | `nutrition` | `hub`, `mqttclient`, `demohome` |

Lines of code, without `kit`:

| | Original: QML and JavaScript | Original: C++ | Twin: C++ taken over | Twin: new C++ |
|---|---:|---:|---:|---:|
| Barista | 694 | 30 | 0 | 910 |
| Team Kanban | 1,109 | 764 | 723 | 1,525 |
| Weather | 1,127 | 64 | 0 | 2,156 |
| Nutrition | 881 | 970 | 917 | 1,357 |
| IoT Dashboard | 669 | 912 | 868 | 1,093 |

## What Qt gave us, and how it's used

| Qt's part | Used for |
|---|---|
| `QWidget`, `QFrame` | the base of every page and of everything painted |
| `QVBoxLayout`, `QHBoxLayout`, `QGridLayout`, `QFormLayout` | arranging everything; the grids get a new number of columns when the width changes |
| `QStackedWidget` | the pages, one shown at a time |
| `QScrollArea` | pages longer than the window |
| `QPainter` | cups, charts, gauges, the radar map, cards, switches, the navigation |
| `QListView`, `QTableView` with a model and a delegate | Kanban's cards, IoT's topics, Nutrition's foods: only what's visible is painted |
| `QPushButton`, `QToolButton`, `QLineEdit`, `QPlainTextEdit` | as they are, with one style sheet for the look |
| `QComboBox`, `QSlider`, `QCheckBox` | as they are, but drawn by our style |
| `QTabBar` | Weather's pages, and Kanban's columns on a phone; the style sheet gives the underline |
| `QDialog`, `QMenu`, `QFileDialog` | a new board, a tile's settings, a column's menu, choosing files |
| `QTimer`, `QVariantAnimation` | brewing, the radar, the switch's slide, the toast's fade |
| `QScroller` | scrolling by finger |
| `QNetworkAccessManager`, `QNetworkDiskCache`, `QSslSocket` | web services, map tiles, MQTT |
| `QJsonDocument`, `QSettings` | saved data and settings |

## What is ours, and how it was made

Qt Widgets comes from the desktop. These are the parts we had to add, all in `kit.cpp`:

| Our part | How it was made |
|---|---|
| `kit::setup()` | sets the palette, one font size for all widgets, and a style sheet built from nine colors |
| `FlatStyle` | a `QProxyStyle` over Qt's Fusion style; it draws the combo box, slider and check box flat and lets Fusion do the rest |
| `Switch` | a `QCheckBox` with its own `paintEvent()`; the knob slides with a `QVariantAnimation` |
| `Segmented` | a painted row of choices; works by tap and with the arrow keys |
| `Chip` | a small rounded button, used as a filter or a label |
| `Card` | a `QFrame` that paints a rounded panel, with a title and a layout inside |
| `NavPane` | one widget that paints itself as a rail or as Android's bottom bar, with count badges |
| `Shell` | the window: `NavPane` and the pages; moves the navigation when the width changes, and handles Android's Back |
| `ScrollPage` | a `QScrollArea` with a column in it that stays readable on a wide screen |
| `FlowLayout` | a `QLayout` that goes on to the next line when there's no more room, like QML's `Flow` |
| `ElideLabel` | a `QLabel` that shortens its text with … instead of pushing the window wider |
| `Toast`, `Dot` | a message that fades away; a colored dot |
| `FingerScroll` | turns `QScroller` on while a finger presses and off for a mouse, so that a mouse can drag things |

*Switch*, *Segmented* and IoT's *Swatches* are **promoted widgets** in the Designer files: Designer
shows an ordinary widget, and the app gets ours.

## How each one was made

### Barista

- The recipes moved from a QML singleton to plain C++ (`coffee.cpp`).
- **The cup** was a QML `Canvas`. Its drawing carried over almost line by line, because `QPainter`
  has the same curves. One function, `paintCup()`, draws both the menu's small cups and the big one.
- **The machine** was some 20 QML items. Here it's one widget that gets a `State` and paints it all.
- **Brewing** is a `QTimer` that fires 30 times a second. It goes by the time that really passed: on
  a slow screen the picture is less smooth, but the coffee isn't late.
- The options are `options.ui`.

### Team Kanban

- `store.cpp` came over as it was. Only the macros that made it visible to QML went.
- **A column's cards** are a `QListView`. The delegate has one function that either measures a card or
  paints it, so the two can't disagree.
- **Dragging** isn't Qt's drag and drop, which would lose the finger to scrolling. The list reads the
  mouse and touch events itself: a mouse drags straight away, a finger holds for a moment first, and
  a finger that moves sooner scrolls the list. A floating label follows, and a line shows where the
  card will land.
- When something changes, columns that still exist are kept, so what you were typing and where you had
  scrolled to stay.

### Weather

- The largest rewrite: the original fetched and worked everything out in JavaScript.
  `service.cpp` now does the requests, and `wx.cpp` the words, units and warnings.
- **Charts** are small painted widgets: a line, the hours, the week's ranges, twenty years of one date.
- **The radar** was 50 QML `Image` items. Here one widget works out which map tiles it needs, fetches
  them and paints the rain over them. It loads all the moments ahead, so playing them doesn't flicker.
- The sky is a gradient behind a transparent scrolling page.

### Nutrition

- `nutrition.cpp` (understanding a meal, the diary, the plan) came over, with its food tables as Qt
  resources.
- **The foods** are a real `QTableView`, with a model, a header and a delegate for the name column.
- **The Nutrition Facts label** is one painted widget that also works out its own height.
- **A meal's lines** are rows of ordinary fields. A row updates itself, so the field you're in keeps
  the cursor.

### IoT Dashboard

- The MQTT client, the simulated house and the hub came over as they were.
- **The tiles** are made once and then only given new readings, up to four times a second. In QML the
  repeater makes them anew.
- Each tile contains all five kinds (value, gauge, switch, slider, text) and shows the one it is.
- **The explorer** keeps your place in the list while the messages keep coming.
- A tile's settings are `tile.ui`, with our color picker promoted into it.

## Twin against original

**The same:** features, texts, colors, layout, sample data, the web services and the saved formats.
Each twin has its own name and data, so both can be installed.

**Different in what you see:**

- Kanban has a rail of icons where the original has a list of names.
- The number of columns can differ by one at the same width.
- The originals fade a few colors and slide a few bars. The twins change them at once.

**Different underneath:**

| | Qt Quick | Qt Widgets |
|---|---|---|
| Language | QML, with JavaScript in it | C++ and Designer forms |
| Updating the screen | bindings: a value changes, and what uses it follows | signals: code says what to read again |
| Drawing | by the graphics chip | by the processor, then copied to the screen |
| Phone manners (finger scrolling, switches, bottom bar) | mostly there | ours to add: `kit.cpp` |
| Lists | `ListView` with a QML delegate | `QListView` or `QTableView` with a painting delegate |
| Qt's libraries in the APK (Barista) | 61 MB | 26 MB |

**Which to choose?** Qt Quick took less code and suits animation and phones better. Qt Widgets makes a
smaller app, is all C++, gives you tables, forms and Designer, and suits tools used with a mouse and
keyboard.

## Problems found on the way

- **Back left the app with a dialog still open.** This was true of every Widgets app built in Quarry.
  It's fixed in Quarry's Qt: Back now closes the dialog or menu first
  ([patch 0032](../patches/qtbase/0032-android-back-closes-widget-dialogs-and-menus.patch)). Apps
  need to be built again to get it.
- **A window that got narrow at once stayed too wide**, for example on unfolding a phone and folding it
  again. The wide layout's minimum size held it. `kit::letShrink()` lifts that.
- **A mouse drag scrolled the page** instead of carrying the card. That's why `FingerScroll` exists.
- **"A glass of red" was logged as an onion**, in both Nutrition apps. Now it's wine.

## What was checked

- **Mac:** all five were opened, configured and built in Qt Creator 20.0.2 with Qt 6.12, without
  compiler warnings, and their forms open in Design mode. Pictures were taken at phone, foldable and
  desktop sizes.
- **Quarry:** all five were opened, configured, built and run through Quarry's own interface, on an
  emulated Android 17 tablet, and tried by touch. All were also run at phone size, and once more from
  the published 0.2.a3. Kanban's dragging
  was tried with a finger and with a mouse.
- **Not checked:** a real tablet or phone, a real MQTT broker, the AI connection, barcode lookup, and
  the file dialogs.
