# Every sample in Qt Widgets

Quarry comes with 21 sample apps, ported from PeroxIDE. All 21 now exist in Qt Widgets:

- **14 have two versions**: the original in Qt Quick (QML), and a twin in Qt Widgets (C++) with the
  same features and the same design. This page is about these pairs.
- **7 were Widgets apps from the start**: Expense Tracker, JS Pad, Manual Samples, Notes Vault, Stock
  Viewer, Time and Invoices, Word Counter.

Every Widgets app has two project files side by side, `CMakeLists.txt` and a `.pro` for qmake. Both
build the same files.

| Qt Quick original | Qt Widgets twin | What it is |
|---|---|---|
| [Barista](../samples/quarry/Barista) | [BaristaWidgets](../samples/quarry/BaristaWidgets) | the touch panel of an espresso machine |
| [TeamKanban](../samples/quarry/TeamKanban) | [TeamKanbanWidgets](../samples/quarry/TeamKanbanWidgets) | boards of cards you drag between columns |
| [Weather](../samples/quarry/Weather) | [WeatherWidgets](../samples/quarry/WeatherWidgets) | forecasts, warnings, radar, airports, history |
| [Nutrition](../samples/quarry/Nutrition) | [NutritionWidgets](../samples/quarry/NutritionWidgets) | a food diary you write in plain words |
| [IotDashboard](../samples/quarry/IotDashboard) | [IotDashboardWidgets](../samples/quarry/IotDashboardWidgets) | live tiles for sensors behind an MQTT broker |
| [GraphingCalculator](../samples/quarry/GraphingCalculator) | [GraphingCalculatorWidgets](../samples/quarry/GraphingCalculatorWidgets) | a calculator with a 2D graph and a 3D surface |
| [StockDashboard](../samples/quarry/StockDashboard) | [StockDashboardWidgets](../samples/quarry/StockDashboardWidgets) | a watchlist with live prices and charts |
| [TrackExplorer](../samples/quarry/TrackExplorer) | [TrackExplorerWidgets](../samples/quarry/TrackExplorerWidgets) | runs and hikes on a map and in 3D |
| [PointCloud](../samples/quarry/PointCloud) | [PointCloudWidgets](../samples/quarry/PointCloudWidgets) | 3D scans turned into meshes to print |
| [NozzleDesigner](../samples/quarry/NozzleDesigner) | [NozzleDesignerWidgets](../samples/quarry/NozzleDesignerWidgets) | a rocket nozzle from a few numbers |
| [MusicPlayer](../samples/quarry/MusicPlayer) | [MusicPlayerWidgets](../samples/quarry/MusicPlayerWidgets) | albums, songs and podcasts |
| [PhotoOrganizer](../samples/quarry/PhotoOrganizer) | [PhotoOrganizerWidgets](../samples/quarry/PhotoOrganizerWidgets) | your photos by month, albums, copies |
| [PopStencil](../samples/quarry/PopStencil) | [PopStencilWidgets](../samples/quarry/PopStencilWidgets) | a photo into pop art and stencils |
| [Assistant](../samples/quarry/Assistant) | [AssistantWidgets](../samples/quarry/AssistantWidgets) | a chat assistant that runs on the device |

![Each app in Qt Quick on the left and in Qt Widgets on the right](widgets-twins.png)

## How the twins are the same

- **They start as Qt Creator makes them.** Each began as *New Project › Qt Widgets Application* in Qt
  Creator on the Mac, once for CMake and once for qmake. So each has `main.cpp`, `mainwindow.h`,
  `mainwindow.cpp` and `mainwindow.ui`, and larger apps have a class with its own form for every page.
- **Two project files, one set of sources.** Open whichever you like, on the Mac or in Quarry.
- **The logic knows nothing of the interface.** The C++ behind the Quick version was taken over nearly
  as it was. It sends a signal when something changed, and the pages read it again.
- **The same helper, `kit.h` and `kit.cpp`.** About 1,400 lines, copied into each project so that each
  stands alone. It holds what a phone app needs and Qt Widgets lacks.
- **Sizes follow the font.** `em()` is the height of a line of text, and every margin and size is a
  multiple of it. Android's text is larger than a desktop's, so fixed pixels wouldn't fit.
- **Layouts for every width.** Wide: a sidebar or rail, and several columns. Phone: a bar along the
  bottom or tabs along the top, and one column. The same widgets move between the two.
- **Fixed colors.** As in the originals, an app is always light or always dark, whatever the system.
- **Its own icon and name** on Android, the same icon as its Quick version.

## How they differ

| | Hardest part | Main Qt tools | Navigation | Forms |
|---|---|---|---|---:|
| Barista | painting and animation | `QPainter`, `QTimer` | one page | 1 |
| Team Kanban | dragging cards | `QListView` with a delegate | rail or bottom bar | 5 |
| Weather | network, maps, charts | `QNetworkAccessManager`, `QPainter` | tabs, and a sidebar of places | 2 |
| Nutrition | understanding text, long pages | `QTableView`, forms | rail or bottom bar | 3 |
| IoT Dashboard | live data | widgets updated in place | rail or bottom bar | 3 |
| Graphing Calculator | the 3D surface | `QRhiWidget`, style sheet by role | side by side, or one of two | 1 |
| Stock Dashboard | one list shown two ways | one model, two delegates | sidebar, or chips on top | 1 |
| Track Explorer | a map and the ground in 3D | `QPainter`, `QRhiWidget` | tabs or bottom bar | 5 |
| Point Cloud | heavy work with progress | `QThreadPool`, `QRhiWidget` | steps in a column, or tabs | 1 |
| Nozzle Designer | fifteen inputs, everything live | sliders and spin boxes, `QRhiWidget` | inputs in a column, or tabs | 1 |
| Music Player | the state of a player | `QMediaPlayer`, `QListView` | sidebar or bottom bar | 7 |
| Photo Organizer | hundreds of pictures, fluid | `QListView`, `QThreadPool`, `QImageReader` | sidebar or bottom bar | 7 |
| Pop Stencil | a neural network | ggml, `QPainterPath` | one page | 1 |
| Assistant | text that arrives as you read | `QLabel` with Markdown, `QThread`, Qt SQL | three columns, or bottom bar | 7 |

Lines of code, without `kit` and the bundled libraries:

| | Quick: QML and JavaScript | Quick: C++ | Twin: C++ taken over | Twin: new C++ |
|---|---:|---:|---:|---:|
| Barista | 694 | 30 | 0 | 925 |
| Team Kanban | 1,109 | 764 | 723 | 1,567 |
| Weather | 1,127 | 64 | 0 | 2,163 |
| Nutrition | 881 | 970 | 917 | 1,428 |
| IoT Dashboard | 669 | 912 | 868 | 1,128 |
| Graphing Calculator | 496 | 1,742 | 1,418 | 557 |
| Stock Dashboard | 435 | 348 | 325 | 560 |
| Track Explorer | 627 | 2,240 | 1,936 | 1,060 |
| Point Cloud | 622 | 2,361 | 2,125 | 796 |
| Nozzle Designer | 608 | 1,469 | 1,244 | 801 |
| Music Player | 1,118 | 2,344 | 2,222 | 1,733 |
| Photo Organizer | 930 | 1,759 | 1,698 | 1,524 |
| Pop Stencil | 790 | 1,744 | 1,649 | 660 |
| Assistant | 1,288 | 2,622 | 2,530 | 1,376 |
| **Together** | **11,394** | **19,369** | **17,655** | **16,278** |

So the interface took about 11,400 lines in Quick and 16,300 in Widgets, plus the forms. Barista and
Weather had their logic in JavaScript, which had to be written again in C++.

## What Qt gave us, and how it's used

| Qt's part | Used for |
|---|---|
| `QMainWindow`, `QWidget`, `QFrame` | the window, the pages, and everything painted |
| `QVBoxLayout`, `QHBoxLayout`, `QGridLayout`, `QFormLayout` | arranging everything; a row turns into a column when the window gets narrow |
| `QStackedWidget`, `QScrollArea` | pages, one shown at a time; pages longer than the window |
| Qt Designer forms | the window of every app, its pages and dialogs. Our own widgets appear in them as *promoted* widgets |
| `QPainter` | cups, charts, gauges, maps, cards, covers, the navigation |
| `QRhiWidget` | 3D by the graphics chip: the surface, the ground around a track, scans, the nozzle |
| `QListView`, `QTableView` with a model and a delegate | cards, songs, episodes, photos, chats, prices, topics, foods: only what's visible is painted |
| `QPushButton`, `QToolButton`, `QLineEdit`, `QPlainTextEdit`, `QDoubleSpinBox` | as they are, with one style sheet for the look |
| `QComboBox`, `QSlider`, `QCheckBox`, `QProgressBar` | as they are, drawn flat |
| `QLabel` | text; Markdown in the assistant's answers |
| `QTabBar` | tabs, underlined as Android has them |
| `QDialog`, `QMenu`, `QFileDialog` | small questions, menus, files and folders |
| `QTimer`, `QVariantAnimation` | brewing, the radar, flying around, the switch's slide, the toast's fade |
| `QScroller`, `QPinchGesture` | scrolling by finger, zooming with two |
| `QThreadPool`, `QThread` | thumbnails, covers, meshes, the neural network, the language model |
| `QMediaPlayer`, `QAudioOutput` | music and podcasts |
| `QNetworkAccessManager`, `QNetworkDiskCache`, `QSslSocket` | web services, map tiles, podcast feeds, downloads, MQTT |
| `QSqlDatabase`, `QJsonDocument`, `QSettings` | saved data |

## What is ours, and how it was made

Qt Widgets comes from the desktop. `kit.cpp` adds what a phone needs:

| Our part | How it was made |
|---|---|
| `kit::setup()` | sets the palette, one font size for all widgets, and a style sheet built from nine colors |
| `FlatStyle` | a `QProxyStyle` over Qt's Fusion style; draws the combo box, slider and check box flat. A slider's handle comes to where you press |
| `Switch` | a `QCheckBox` with its own `paintEvent()`; the knob slides with a `QVariantAnimation` |
| `Segmented` | a painted row of choices; works by tap and with the arrow keys |
| `Chip`, `Card`, `Dot`, `Toast` | a small rounded button, a rounded panel, a colored dot, a message that fades away |
| `NavPane` | one widget that paints itself as a rail or as Android's bottom bar, with count badges |
| `Shell` | `NavPane` and the pages; moves the navigation when the width changes, and handles Android's Back |
| `ScrollPage`, `FlowLayout`, `ElideLabel` | a page that scrolls; a layout that goes on to the next line; a label that shortens its text with … |
| `FingerScroll` | turns `QScroller` on for a finger and off for a mouse, so a mouse can drag things. A finger that goes up or down from a slider scrolls the page |

Some parts are shared by a few apps only:

| Our part | In | How it was made |
|---|---|---|
| `scene.cpp` | Track Explorer, Point Cloud, Nozzle Designer | a 3D scene (points as balls, a lit mesh, lines) and its camera, drawn with QRhi. **The Quick and the Widgets version use the same file**; `sceneview` shows it in Quick, `scenewidget` in Widgets |
| `surface.cpp`, `graph.cpp` | Graphing Calculator | the same idea: one drawing, two thin wrappers |
| `SettingSlider`, `Readouts` | Point Cloud, Nozzle Designer | label, number and slider in one widget, set up in the form with its own properties; a painted list of readings |
| `PhotoGrid`, `Thumbs` | Photo Organizer | a list whose rows are a month's heading or photos side by side; thumbnails made on other threads and kept on disk |
| `Covers`, `SeekBar`, `RoundButton` | Music Player | covers read in the background, the time bar, round icon buttons |
| `MessageView`, `Composer` | Assistant | a message with text, code and tool calls; a text field that grows |

## How each one was made

### Barista
- The recipes moved from a QML singleton to plain C++ (`coffee.cpp`).
- **The cup** was a QML `Canvas`. Its drawing carried over almost line by line, because `QPainter`
  has the same curves. **The machine** was some 20 QML items; here it's one widget that paints a
  `State`.
- **Brewing** is a `QTimer` that goes by the time that really passed: on a slow screen the picture is
  less smooth, but the coffee isn't late.

### Team Kanban
- `store.cpp` came over as it was. **A column's cards** are a `QListView`.
- **Dragging** isn't Qt's drag and drop, which would lose the finger to scrolling. A mouse drags
  straight away, a finger holds for a moment first.
- When something changes, columns that still exist are kept, so what you were typing stays.

### Weather
- The largest rewrite: the original fetched and worked everything out in JavaScript.
- **The radar** was 50 QML `Image` items. Here one widget works out which map tiles it needs, fetches
  them and paints the rain over them.

### Nutrition
- `nutrition.cpp` (understanding a meal, the diary, the plan) came over.
- **The foods** are a `QTableView`. **The Nutrition Facts label** is one painted widget that also
  works out its own height.

### IoT Dashboard
- The MQTT client, the simulated house and the hub came over.
- **The tiles** are made once and then only given new readings, up to four times a second.

### Graphing Calculator
- **The keypad** is 40 ordinary buttons in the form. Each has a *role* (digit, function, operator…),
  and the style sheet colors them by it. One connection in the code serves all of them.
- **The 3D surface** follows PeroxIDE's latest version: two lights that stay with the viewer, a soft
  highlight, and smooth edges only while it stands still. The Quick version got the same.

### Stock Dashboard
- **The watchlist** is one model with two delegates: rows for the sidebar, chips for a phone's strip.
- **The chart** is one painted widget with a crosshair.

### Track Explorer
- Reading GPX and FIT, the tiles and the map painting came over; the map changed from a Quick item to
  a widget by swapping its base class.
- **The ground in 3D** was tiles painted one by one. Now both versions draw it with the graphics chip:
  25,000 heights, with the track as a tube lying on it.

### Point Cloud
- Reading files, cleaning and meshing came over. They run on other threads; the window only shows how
  far they are.
- The steps are cards in one column. On a phone the same cards are shown a few at a time, by tabs.

### Nozzle Designer
- The physics and the STL and STEP files came over: both versions write the same files.
- Fifteen inputs, and a new design at every movement of a slider. It takes well under a millisecond.

### Music Player
- The player, tag reader and podcasts came over.
- **One model serves every list.** Each kind of list has its own delegate: covers in columns, songs,
  episodes with their *Download* and *Mark* buttons painted in.

### Photo Organizer
- Reading folders, EXIF and finding copies came over.
- **The grid** is a list. Each row is a heading or as many photos as fit, painted by one delegate, so
  thousands of photos cost no more than those you see.

### Pop Stencil
- The neural network, the tones and the tracing came over.
- **ggml with qmake**: a small `ggml.pri` lists its sources. Four tiny files stand in for those whose
  names would clash.

### Assistant
- The model, tools and chats came over; llama.cpp builds with qmake too.
- **While an answer is written**, only the last part of the last message changes, so the rest doesn't
  flicker. The list follows the text unless you scroll up.

## Twin against original

**The same:** features, texts, colors, layout, sample data, web services and saved formats. Each twin
has its own name and data, so both can be installed.

**Different in what you see:** Kanban has a rail of icons where the original has a list of names; the
number of columns can differ by one at the same width; the Assistant's *Model & tools* takes the place
of the chats on a middle-sized window, where the original slides in a drawer; the originals fade a few
colors and slide a few bars, the twins change them at once.

**Different underneath:**

| | Qt Quick | Qt Widgets |
|---|---|---|
| Language | QML, with JavaScript in it | C++ and Designer forms |
| Updating the screen | bindings: a value changes, and what uses it follows | signals: code says what to read again |
| Drawing | by the graphics chip | by the processor, then copied to the screen; 3D by the graphics chip |
| Phone manners (finger scrolling, switches, bottom bar) | mostly there | ours to add: `kit.cpp` |
| Lists | `ListView` with a QML delegate | `QListView` or `QTableView` with a painting delegate |
| Qt's libraries in the APK (Barista) | 61 MB | 26 MB |

**Which to choose?** Qt Quick took less code and suits animation and phones better. Qt Widgets makes a
smaller app, is all C++, gives you tables, forms and Designer, and suits tools used with a mouse and
keyboard.

## Problems found on the way

Making these apps showed faults in Quarry's Qt. They are fixed there, so **your own apps get the fixes
too** when you build them again:

- **3D in a Widgets app stayed black** the first time it was shown, until something else in the window
  changed ([patch 0033](../patches/qtbase/0033-widgets-compose-gpu-widgets-as-just-painted.patch)).
- **Apps built from a `.pro` had no HTTPS.** OpenSSL was only added to CMake builds
  ([patch 0034](../patches/qtbase/0034-android-qmake-apps-with-openssl.patch)).
- **An empty strip stayed at the top** after the screen keyboard closed, when the text field was near
  the bottom ([patch 0035](../patches/qtbase/0035-android-no-margin-left-after-the-keyboard.patch)).
- **Back left the app with a dialog still open**
  ([patch 0032](../patches/qtbase/0032-android-back-closes-widget-dialogs-and-menus.patch)).

And traps in Qt Widgets that `kit.cpp` gets around:

- With a style sheet, a page's labels **lose the fonts and colors** they were given as soon as the page
  is put into another one. `AA_UseStyleSheetPropagationInWidgetStyles` prevents it.
- Qt never scrolls from a slider, so a settings page full of sliders couldn't be scrolled by finger.
- A window that got narrow at once, as when folding a phone, stayed too wide.

## What was checked

**On the Mac**
- Each of the 21 Widgets samples was opened, configured and built in Qt Creator 20.0.2, once with its
  `CMakeLists.txt` and once with its `.pro`, and its main form was opened in Designer.
- All 35 samples were also built from the command line, 56 builds in all, without a compiler warning.
- Each pair was photographed with the same content, and compared.

**In Quarry, on an emulated tablet with Android 17**
- Each of the 21 was opened, configured, built and started through Quarry's own menus, with CMake and
  with qmake: 42 builds.
- The 14 twins were tried by touch, at the size of a tablet and of a phone: scrolling, sliders, dialogs, 3D
  views, the screen keyboard, Back.
- *Pop Stencil* downloaded its model and cut out a subject. *Assistant* downloaded its smallest model and
  answered with the calculator's help. *Stock Dashboard*, *Track Explorer* and *Weather* loaded live data.
- The four Qt Quick versions that got new 3D or graph code were turned by finger as well.

**Between the versions**
- *Nozzle Designer* writes the same STL and CSV files from both, and the same STEP file but for its date.

**Not checked**
- A real tablet or phone. So how smoothly the 3D views turn there isn't known.
- The system's file pickers, a real MQTT broker, *Nutrition*'s barcode lookup, and the *Assistant* with Ollama or a
  server.

Two things to know when you try them:

- *Assistant*'s smallest model sometimes garbles a number when it repeats it. The calculator's own
  result, in the green box above the answer, is right.
- On this Mac's emulator, with its fast graphics, Qt Quick apps show icons and emoji as black boxes. With
  software graphics the same apps are right. It's the emulator: the Widgets versions don't have it.

