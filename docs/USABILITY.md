# Quarry usability checklist

"Fully usable" means a developer can do all of this in Qt Creator on the tablet, from the UI,
with no scripts. Each item is checked on the emulator first, then on real hardware.

Legend: ✅ verified (emulator; 📱 = also on a Galaxy Tab SM-X840, Android 17) · 🔧 works with caveats · ⬜ not yet checked · ❌ known broken

## Start-up and setup
- ✅ Install the APK, first launch unpacks the Toolchain Set, Qt, NDK, SDK and docs
- ✅ Plugins load with no errors; tools are detected (clang, clangd, ninja, cmake)
- ✅ Android kit "Qt 6.12.0 for Android arm64-v8a" auto-created, without warnings, and the only one
- ✅ Preferences → SDKs: "Android settings are OK", with JDK, SDK and NDK found
- ✅ Settings, recent projects and the open session persist (saved whenever the app goes to the
  background; Android kills apps rather than letting them exit). Last session is restored
- ✅ No first-run noise (Lua language-server errors and the "Link with Qt" prompt are gone)

## Projects
- ✅📱 Projects show their full source tree; bundled examples open as a copy in ~/projects
- ✅📱 WordCounter (a port of a PeroxIDE sample: form + code-behind) created, edited, built
  and run from the IDE (samples/quarry/WordCounter, docs/quarry-wordcounter.png)
- ✅ File → New Project → Qt Widgets Application (CMake) → configures and builds
  (docs/qtide-build-from-ide.png); default location ~/projects
- ✅ File → Open Project with Qt's own file dialog (Android's picker can't see app files)
- ✅ Welcome → Examples lists 240 bundled Qt examples with thumbnails; Help shows the docs
- ✅📱 qmake projects: New Project → Qt Widgets Application → qmake parses, builds, deploys and
  runs (Galaxy Z Fold). The packaged mkspec pointed qmake at the Mac's NDK compiler
  (`NDK_HOST = darwin-x86_64`); it now uses the on-device `linux-aarch64` toolchain
- ✅📱 Qt Quick application template (CMake) builds and runs
- ✅ File dialogs on shared storage: after *File › Allow Access to Device Folders…*, a file in
  Download opened, edited and saved. An SD card (a virtual one) appears in the sidebar, and a
  project on it was opened, configured and built. A path that is typed and entered at once works
  too: the file model forgot folders below `/`, which apps may not list (Qt patch 0031)

## Editing
- ✅ clangd: semantic highlighting and live diagnostics
- ✅📱 Code completion (clangd), including members of uic-generated form classes
- ✅ Follow Symbol in C++ and QML, Alt+Left back, Find References; QML completion and checks by qmlls.
  Until a project is configured, QML modules other than QtQuick show as not found
- ✅ Soft keyboard: dialogs move above it, and the line that was tapped stays in view
- ✅ Touch: long press opens context menus; Back closes the top popup/dialog/extra window
- ✅ Splitter resizing by touch

## Build, deploy, run
- ✅ Build produces an APK; Compile Output and Issues panes work (~2 min for a Widgets app)
- ✅ Deploy to the same tablet, or another device on the Wi-Fi: Build → Devices… (see below).
  Pair once with the pairing code; afterwards the IDE reconnects to the last address at start.
  Termux's adb has no mDNS: the dialog now finds adbd's port by scanning loopback ports.
  ✅📱 reconnects automatically after the IDE restarts
- ✅📱 Run: the app installs and launches on the tablet (docs/qtide-run-from-ide.png).
  Real tablet in DeX: Examples → Calqlatr → configure → build (1m36s) → pair/connect →
  Run; the app opens in its own window next to the IDE (docs/qtide-tablet-dex-run.png)
- ✅📱 Application Output shows the app's logcat
- ✅ Clean, rebuild, switching build configurations

## Form editor
- ✅📱 Qt Widgets Designer in the IDE (Design mode): widget box, object inspector, property
  editor, action and signal/slot editors (docs/quarry-form-editor.png)
- ✅📱 Drag a widget from the widget box into a form, by touch or mouse
  (docs/quarry-form-editor-drop.png). Qt patch 0010: in-app drags no longer go through
  Android's cross-app drag; patch 0009 fixes a crash-free failure in that path

## Tools
- ✅ Integrated terminal: bash in the project dir with the toolchain environment, colours,
  soft-keyboard input (git, cmake, ls --color checked). Font: Source Code Pro from next build
- ✅ Git, in the terminal and in Tools → Git
- ✅ SSH: clone and push against a test server; `git@` links in Open from Git Link; a refused key says
  so. GitHub's host key is built in. 🔧 Keys with a passphrase through the agent not checked
- ✅📱 C++ debugging: see "Every menu item and button" below

## Look and feel
- ✅ Menu bar drawn by Qt (Android has no action bar for it)
- 🔧 Scaling: dialogs and editor text are large, the mode bar and pane labels small
- ✅📱 Small screens (a foldable's ~7" inner screen, phones): the IDE is scaled so its short side
  gets ~900 logical px; big screens keep 1. Override: a number in `files/.qtide/scale_factor`
- ✅📱 Combo boxes open on a tap (Qt patch 0011: showing the popup blocked longer than Qt's
  400 ms guard, so the tap's own release closed it again)
- ✅📱 Dialogs have a title bar (title, ✕ = Cancel/Escape) and can be dragged by it with a
  finger, mouse or touchpad; Android draws no window frames
- ✅📱 Soft keyboard: opens only after a tap (no longer by itself when a field gets focus, e.g.
  the editor restored at start-up or the Locator); a dialog too tall for the space above it
  slides up so the field being typed in and its buttons stay visible
- ✅📱 Finger drag scrolls the code editor, output panes and lists (with momentum) instead of
  selecting text; a tap still places the cursor, double tap selects a word. Mouse and touchpad
  drags still select
- ✅📱 Touchpad: two-finger swipe scrolls (Qt patch 0012; Android 14+ sends it as a two-finger
  touch drag, which Qt treated as a drag-select); wheel events also work
- ✅ Touchpad: right click, by click or tap with two fingers (Qt patch 0024; since Android 14 a
  touchpad's events are a mouse's made by a finger, which Qt took for touch). Tested with a virtual
  touchpad and mouse, `scripts/pointer.py`. The S Pen's side button is a right click (not tested)
- ✅ Dark mode: forms and their previews are drawn in the system's colors by plain Fusion, not with the
  theme's touches (`plainStyle`), and follow the system live; the Android palette and Fusion's
  outlines have enough contrast (Qt patch 0026)
- ✅ Text editor font defaults to 14 pt (was 9); a size set in Preferences is kept
- ✅📱 Lists and trees: a finger drag scrolls without selecting the item it started on (the
  press is held back until the finger lifts or rests 0.3 s, so taps and long-press still work)
- ✅📱 No stray text-cursor handle left on screen after a dialog closes or a wizard page
  changes (Qt patch 0013)
- ✅📱 QML language server (qmlls) on by default: started per project with its build folder
  and Qt's QML modules. The Qt Quick wizard's "QT_QML_GENERATE_QMLLS_INI" box is greyed out
  by design for Qt 6.10+ (not needed)
- ✅ No "Configure Android Options?" notice: Quarry sets up its SDK and kits itself
- ✅📱 Samsung DeX: resizable/maximisable window, app runs in its own window beside the IDE;
  switching DeX ↔ tablet mode keeps the IDE session
- ✅ Files open with one tap; with a Book Cover keyboard attached Android hides the soft keyboard
  (expected), physical keys and Ctrl+Z work
- ✅ 16 KB memory pages, on an Android 16 emulator that has them: all 213 programs start, and CMake
  and qmake apps build and run. libandroid-spawn from Termux was aligned for 4 KB only, so
  Ninja, CMake and Java didn't start; it's built here now, and packaging refuses such libraries
- ✅ App icon (adaptive, with themed-icon layer)
- ✅ Rotation and split screen, both ways, without a restart
- ✅ Android's switch between light and dark: forms follow at once; Quarry offers to restart

## Fixed along the way
- Crash: Android aborts ("deadlock protector") when the IDE repaints while Android waits on it
  during pause — the background settings save is deferred
- Crash on Run: `RunControl::aspectData<T>()` used dynamic_cast across plugin libraries;
  Android loads plugins RTLD_LOCAL and typeinfo without a key function is per-library
- "Android build SDK version is not defined": sdkmanager (cmdline-tools jars) is now shipped
- CMake from the IDE: the on-device NDK always uses the legacy toolchain file

## Debugging (2026-12-21, Galaxy Tab, DeX)
- ✅📱 F5 on WordCounter: build, deploy, lldb-server via run-as, attach. Stops at a breakpoint in
  main() and in MainWindow::countWords; Locals, Stack (incl. moc frames), Breakpoints views;
  Continue; Shift+F5 stops the app; the IDE stays up (docs/quarry-debugger-*.png)
- ✅📱 Startup reconnect retries the saved wireless-debugging address (3 s, +10 s, +30 s, +60 s);
  the port scan disconnects ports that are not adbd

## Examples and kits
- ✅📱 Welcome → Example → Copy Project and Open: the copy is writable, configures, shows the
  full tree, builds and runs (Qt Quick Controls Contact List, docs/quarry-contactlist-run.png)
- ✅📱 Only the "Qt 6.12.0 for Android arm64-v8a" kit is offered (stale ABI-named and desktop
  kits are dropped)
- ✅📱 Qt patch 0008 now re-exposes a window after a skipped frame (the IDE could freeze on a
  stale image after another app's window closed)

## Galaxy Z Fold (2026-12-21, SM-F971B, Android 17, inner screen)
- ✅📱 GraphingCalculator (CMake, Qt Quick) configured, built, deployed and run on the device
  itself over adb tcpip. A phone with "adb tcpip 5555" appears to its own adb as emulator-5554;
  Quarry now treats an emulator serial without an AVD name as hardware (it was shown as an
  unusable emulator)
- ✅📱 qmake Widgets project from the wizard: builds, deploys, runs
- ✅📱 ExpenseTracker (samples/quarry/ExpenseTracker, a port of PeroxIDE's expense-tracker):
  qmake + Qt Widgets + Qt SQL (SQLite) + Designer forms with promoted chart widgets; opened,
  built, deployed and run from Quarry on the Fold (docs/quarry-expensetracker-dashboard.png)
- ✅📱 Quarry's samples (samples/quarry: GraphingCalculator, WordCounter, ExpenseTracker) are
  bundled and copied to ~/projects on first start, once each; existing folders are left alone
- ✅📱 Project tree: one tap opens a file, or opens/closes a folder (Android)
- ℹ️ Qt Widgets apps on Android don't scroll with a finger by themselves; the samples use
  `QScroller::grabGesture(viewport, LeftMouseButtonGesture)` (works on the Fold)
- 🛠 tools/qshot: screenshots of a desktop Qt app at phone/foldable/desktop sizes (offscreen),
  listing widgets that are too wide; used to check the samples are responsive
- ✅📱 Qt for Android, native menu bar: a QMainWindow with a QMenuBar gets Android's action bar
  (⋮ menu), which is drawn over the window without being in the safe area, so the window's top
  (toolbar, first line) hid under it, resized or not. Fixed in Qt (patch 0015): the safe area
  starts below a showing action bar and is re-sent when it shows or hides; checked full screen
  and in freeform windows on the Fold.
- ✅📱 Soft keyboard in Quarry's text fields: no auto-capitals or word predictions (code, paths)
- ✅📱 JsPad (samples/quarry/JsPad, port of PeroxIDE's js-pad): CMake + Widgets + Qt Qml
  (QJSEngine on a worker thread), a Qt resource font, a promoted editor widget; built and run
  from Quarry on the Fold
- ✅📱 NotesVault (samples/quarry/NotesVault, port of PeroxIDE's notes-vault): CMake + Widgets,
  UI in code, Markdown reading view, tasks, wiki links, backlinks; built and run from Quarry
  on the Fold (docs/quarry-notesvault.png)
- ℹ️ Responsive breakpoints in samples are in font heights, not pixels: Android's default font
  is much larger relative to the window than a desktop's, so pixel breakpoints cram layouts
- ℹ️ Android's fonts render ☐/☑ as odd fallback glyphs; □/▣ render cleanly
- ✅📱 TeamKanban (samples/quarry/TeamKanban, port of PeroxIDE's team-kanban): CMake + Qt Quick
  (QML module, a C++ QML_SINGLETON store, a QML singleton theme); drag and drop by touch
  (press and hold) verified on the Fold (docs/quarry-teamkanban.png)
- ℹ️ QML: `set_source_files_properties(... QT_QML_SINGLETON_TYPE)` must come before
  `qt_add_qml_module`; the Basic style follows a dark system palette unless the window sets one;
  ◷ and ✕ are missing from Android's fonts
- ✅📱 Barista (samples/quarry/Barista, port of PeroxIDE's barista): pure QML (a JS singleton,
  a Canvas cup with layers, waves and steam, Timer-driven brewing); brewed on the Fold
  (docs/quarry-barista.png)
- ℹ️ QML Basic style on Android: set every palette role (window, base, button, mid, midlight,
  dark, …) or the unset ones follow a dark system theme (slider and switch tracks went black)
- ✅📱 Weather (samples/quarry/Weather, port of PeroxIDE's weather-dashboard): Qt Quick with
  XMLHttpRequest to Open-Meteo, NOAA, RainViewer, OSM tiles and aviationweather.gov; runs
  on the Fold with live data (docs/quarry-weather-radar.png)
- ✅ Fixed: apps built in Quarry had no HTTPS ("No functional TLS backend"): Qt's CMake only
  bundles OpenSSL when a plugin carries `_qt_internal_android_openssl_needed`, which nothing
  sets; patch 0004 now also counts the OpenSSL TLS plugin
- ✅📱 Time & Invoices (samples/quarry/TimeInvoices, port of PeroxIDE's time-invoices): Qt
  Widgets + SQLite + QPdfWriter; saving an invoice PDF through Android's own save picker
  works (content: URI via QFile) (docs/quarry-timeinvoices.png)
- ℹ️ Android fonts are pixel-sized: QFont::pointSizeF() is -1, so "pointSizeF() * 1.4" and
  style sheets in pt relative to it break; scale pixelSize() there (fixed in ExpenseTracker too)
- ℹ️ Qt for Android has QT_CONFIG(printdialog) but no printers: samples hide Print there
- ✅📱 Stock Viewer (Widgets) and Stock Dashboard (Qt Quick) (samples/quarry/StockViewer,
  StockDashboard): ports of PeroxIDE's stock-viewer and stock-dashboard sharing one
  Qt Network data class (Yahoo Finance + SEC EDGAR); live data on the Fold
  (docs/quarry-stockviewer.png, docs/quarry-stockdashboard.png)
- ✅📱 Nutrition (samples/quarry/Nutrition, port of PeroxIDE's nutrition-tracker): Qt Quick +
  a C++ QML singleton (food database, plain-words parser, diary as JSON, Ollama/OpenAI-
  compatible AI, Open Food Facts barcodes); "spag bol and a glass of red wine" understood on
  the Fold (docs/quarry-nutrition.png). Navigation icons are emoji: Android's fonts lack many
  geometric symbols, but always have emoji
- ✅📱 IoT Dashboard (samples/quarry/IotDashboard, port of PeroxIDE's iot-dashboard): Qt Quick +
  C++ hub; the device Qt has no Qt MQTT, so the sample carries a small MQTT 3.1.1 client on
  QSslSocket (checked against test.mosquitto.org from the Mac). Demo home runs on the Fold;
  the porch switch round-trips (docs/quarry-iotdashboard.png)
- ⚠️ Not in the device Qt yet: Qt Multimedia (needed for the music-player port), Qt MQTT,
  Quick3D/Graphs
- ✅📱 Track Explorer (samples/quarry/TrackExplorer, port of PeroxIDE's track-explorer): GPX and
  FIT (own decoder), OSM map and Terrarium 3D terrain as QQuickPaintedItems (no Quick3D needed);
  touch-turned on the Fold with real elevation tiles (docs/quarry-trackexplorer-3d.png)
- ⚠️ QML: a binding written `{ Store.revision; return f() }` may not re-run: compiled bindings
  can drop the bare statement and the dependency with it. Read the property in the
  expression (`Store.revision >= 0 ? f() : null`). Fixed in Team Kanban and Nutrition
- ℹ️ JS arrays reach a C++ QVariantList property as QJSValues inside: unwrap with
  QJSValue::toVariant()
- ℹ️ tools/qshot keeps test runs' data under $HOME: it interposes QStandardPaths::writableLocation
  (macOS ignores $HOME, and Qt's test mode doesn't move ~/Library) and uses INI settings
- ✅📱 Fonts: Quarry bundles Noto Sans Symbols 2 and Noto Sans Math as fallbacks (Android's own fonts
  lack ☐ ☑ ✕ ◷ ✎ ⤢ …), and JetBrains Mono and Fira Code for the editor. Preferences › Text Editor ›
  Add Font… copies any .ttf/.otf into ~/.local/share/fonts (Android has no way to install one).
  Apps built in Quarry get the two symbol fonts too (patch 0014: the Android font database reads
  the app's assets/fonts; Quarry's Android template carries them)
- ✅📱 Graphing Calculator's 3D surface is now on the GPU (QQuickRhiItem + qt_add_shaders, no Quick3D),
  as the original's newer 3D View; built with qsb on the Fold and turned by touch. Phone layout
  as the original's: Calculator | Graph switch
- ✅📱 Resized on the Fold (freeform windows, `am task resize`; scripts/resize-on-device.sh): phones get Android's
  bottom navigation bar (icon in a tinted pill over the name: NavBar.qml for Qt Quick, navbar.cpp
  for Widgets) instead of desktop-looking tabs; the unfolded Fold (~49 em on Android) gets the
  wide layouts (breakpoints 40–44 em, was up to 56). Fixed at phone widths: Weather's overview
  spilling right, Nutrition's macros, Barista's gauges, Time & Invoices' and Expense Tracker's
  dashboards (one page's minimum width widened the whole stack: pages now Ignored horizontally)
- ✅📱 Photo Organizer (samples/quarry/PhotoOrganizer, port of PeroxIDE's photo-organizer): a month-by-
  month library as a ListView of rows (only rows near the screen exist), thumbnails from an async
  image provider on Qt's thread pool cached on disk, its own EXIF reader/writer, albums, turns,
  duplicates (size, then SHA-1), import, the trash; built in Quarry and resized on the Fold
  (docs/quarry-photoorganizer.png). Notes Vault: the bottom bar and a round New note button
- ℹ️ QML Image in a layout: its implicit size is its bitmap's, so an icon made at the screen's
  density came out 2.6× too big on the Fold (not on a 1× Mac): wrap it in an Item of the icon's size
- ℹ️ `slots` is a Qt macro: a variable of that name doesn't compile
- ✅📱 Pop Stencil (samples/quarry/PopStencil, port of PeroxIDE's pop-stencil): the subject is found by
  U²-Net-p run with ggml, llama.cpp's tensor library (vendored, CPU backend only), from the ONNX file
  read by the app; ggml builds on the device in Quarry in under a minute, the model downloads over
  https, and a mask takes about a second on the Fold; pop art, own SVG tracer, stencils exported
  into an Android folder through the folder picker (docs/quarry-popstencil.png)
- ℹ️ qt_add_qml_module RESOURCES are under :/qt/qml/<URI>/, not :/
- ✅📱 Point Cloud Studio (samples/quarry/PointCloud, port of PeroxIDE's point-cloud): scans to
  printable meshes (PCA normals, signed distance + surface nets, terrain grids, Taubin smoothing),
  matching the original's meshes to the triangle; points and mesh drawn by the GPU (instanced
  sphere impostors in a QQuickRhiItem); the vase meshes in about 1 s on the Fold; built in Quarry
  and resized on the Fold (docs/quarry-pointcloud.png)
- ℹ️ A QML singleton file (pragma Singleton) needs set_source_files_properties(... QT_QML_SINGLETON_TYPE
  TRUE) before qt_add_qml_module, or it's undefined at run time
- ✅📱 Nozzle Designer (samples/quarry/NozzleDesigner, port of PeroxIDE's nozzle-designer): ideal-
  rocket nozzle design whose numbers match the original's; profile and flow drawn with QPainter,
  the nozzle or cluster in 3D by the GPU (Point Cloud Studio's view, reused); STL, STEP and CSV
  export; built in Quarry and resized on the Fold (docs/quarry-nozzledesigner.png)
- ✅📱 Manual Samples (samples/quarry/ManualSamples, port of PeroxIDE's manual-samples): Qt Widgets;
  each page shows code cut from its own compiled source and runs it; SQLite, threads, dialogs and
  the system pickers checked on the Fold; built in Quarry and resized on the Fold
  (docs/quarry-manualsamples.png)
- ℹ️ Android Widgets apps: QFontDatabase's FixedFont is Roboto (name Droid Sans Mono first); a light
  app should call styleHints()->setColorScheme(Qt::ColorScheme::Light) or the status bar's icons
  stay white on the light window
- ✅📱 Assistant (samples/quarry/Assistant, port of PeroxIDE's ai-assistant): Qt Quick + llama.cpp
  1.2.0 in-process (libllama + ggml CPU, builds in ~80 s on the Fold). Model downloaded in the app;
  0.5B answers with tool calls at 66 tok/s on the Fold; Ollama/OpenAI engines, MCP over stdio and
  HTTP checked on the Mac (llama-server); built in Quarry and resized on the Fold
  (docs/quarry-assistant.png)
- ℹ️ Qt SQL: an empty QString() binds as NULL; NOT NULL text columns need QString("") instead
- ✅📱 Music Player (samples/quarry/MusicPlayer, port of PeroxIDE's music-player): Qt Quick + Qt
  Multimedia, own tag reader (ID3, MP4, FLAC/Vorbis, RIFF). Quarry's device Qt now includes Qt
  Multimedia (Android backend, no FFmpeg). Played albums and a podcast episode on the Fold,
  resume and played-marking checked; built in Quarry and resized (docs/quarry-musicplayer.png)
- ℹ️ Qt Multimedia's Android backend: no positionChanged while playing (poll position) and
  seeks before playback are ignored (seek once playing)
- ✅📱 Updated samples reach ~/projects: each bundled sample has a version; Quarry replaces a copy
  that is as it copied it (listed in ~/.qtide/samples/<name>.files; older copies: all files from
  one burst) and keeps one that was edited, and doesn't bring back one that was deleted
- ✅📱 Music Player, a folder picked with Android's picker (content://): songs are found, read
  and played; covers beside them (cover.png…) now show too: they are looked up in the folder's
  own listing, as a content:// file's address can't be made from a neighbour's by its name

- ✅ Five samples again in Qt Widgets (samples/quarry/*Widgets, see docs/WIDGETS-TWINS.md): opened,
  configured and built in Qt Creator on the Mac, then opened, configured, built and run through
  Quarry's interface on the Android 17 emulator, at tablet and phone size, by finger; Kanban's
  dragging also with a mouse. Not yet on a real device.
- ✅ All 21 samples in Qt Widgets, each with CMakeLists.txt and .pro (see docs/WIDGETS-TWINS.md)
- ✅ File > Fresh Copy of a Sample: copies one from the APK to a new folder in ~/projects and opens it
- ✅ QRhiWidget/QOpenGLWidget: composed with the texture just painted (patch 0033); before, the first
  showing was black. A widget drawn that way isn't blended with what's under it: give it an opaque
  background
- ✅ qmake bundles OpenSSL from OPENSSL_ROOT_DIR when the project uses Qt Network (patch 0034)
- ✅ The safe area after the keyboard pushed the window up (patch 0035, a fault of patch 0015)
- ℹ️ With an application style sheet, widgets lose their own font and palette when their page is put
  into another widget, unless AA_UseStyleSheetPropagationInWidgetStyles is set
- ℹ️ QAbstractScrollArea never scrolls from a slider; the samples' kit.cpp answers ScrollPrepare for
  sideways sliders itself
- ✅ Widgets apps: Android's Back is Cancel (patch 0032): it closes a dialog, menu or combo box
  popup before it leaves the app
- ℹ️ QScroller's LeftMouseButtonGesture also takes a real mouse's drags, and then sends the widget a
  release far outside it. The twins' kit.cpp turns it on for fingers only.
- ℹ️ A layout keeps its window at least as wide as its content: a window made narrow in one step
  (folding, turning) stays too wide unless its layout has SetNoConstraint

## Devices, exporting and app settings (2026-12-23)

- ✅📱 Build → **Devices…**: lists connected devices (*Run Here* picks the one Run uses),
  this device's state, and devices nearby. Discovery is Android's NsdManager (apps can't
  send mDNS themselves: EPERM), through `io.qtide.QuarryDevices`; Termux's adb has no mDNS.
  Seen working: the phone emulator found the Fold on the Wi-Fi.
- ✅📱 This device: *Open Wireless Debugging* opens Settings beside Quarry and posts a
  notification with a reply field for the pairing code (the Settings dialog closes if Quarry
  comes to the front). Pairing uses the pairing port found by discovery; connecting uses the
  connect port, or the old loopback port scan when discovery sees nothing.
- ✅📱 Other devices: pair by code (field next to the device) or QR code (Android Studio's
  `WIFI:T:ADB;S:<name>;P:<password>;;` scheme; Quarry waits for that service name). By
  address for anything discovery can't see.
- ✅📱 Paired devices are reconnected whenever they appear (also when Quarry comes back to
  the front), and become the run device when the current one isn't there.
- ✅📱 Run with no device, or a disconnected one, opens Devices.
- ✅📱 Build → **Build and Export APK…** (also the tray button under Build in the mode bar):
  builds, then saves the APK through Android's file picker (any folder or cloud provider).
- ✅📱 Build → **Android App Settings…**: icon (any image; saved as
  `android/res/drawable/quarry_app_icon.png`), app name, package, version and code, *Runs
  on* / *Built for* Android 16 or 17, and permissions, written into CMakeLists.txt
  (`set_target_properties`, `qt_add_android_permission`) or the .pro file (`ANDROID_*`;
  Qt patch 0016 adds `ANDROID_APP_NAME`, `ANDROID_PACKAGE_NAME`, `ANDROID_APP_ICON` and
  `ANDROID_PERMISSIONS` to qmake). Settings already in the file are changed where they are.
- ✅ Apps default to minSdk 36 (Android 16): androiddeployqt's default, patch 0016. Quarry
  itself still targets SDK 28 (it must, to run its toolchain from its files directory).
- ✅📱 Checked on the Android 17 phone emulator: Devices fits a phone screen; the QR code
  decodes to `WIFI:T:ADB;S:quarry-…;P:…;;`; App Settings on WordCounter wrote the block,
  the installed app shows "Word Counter", the chosen icon, CAMERA, minSdk 36; Build and
  Export APK saved the full 37.7 MB APK to Downloads through Android's picker.
- ✅📱 Devices nearby show the name they give themselves (Wireless debugging's TXT
  `given_name`, e.g. "Sam's Galaxy Tab") with the serial underneath; unpaired ones say how
  to pair, and Connect on one says it isn't paired yet.
- ✅📱 A device whose record lapses stays listed for 10 minutes (phones in power saving
  miss the multicast queries that refresh it, though their port still works; seen with the
  Fold, whose record expired after 2 minutes). Opening Devices, or coming back to Quarry,
  restarts the queries so answers come quickly.
- ✅ This device: a pairing code that comes in before discovery has seen the pairing
  screen is kept; Quarry pairs when the screen shows up, or after 5 s tries the device's
  own open ports (for networks that drop multicast).
- ✅📱 *Open Wireless Debugging*'s intent lands on Developer options with Wireless
  debugging highlighted (Android 17 emulator).
- ✅📱 Pairing this device by code, start to finish, on the Android 17 emulator at tablet size:
  Open Wireless Debugging (splits the screen), code typed into Devices, Enter, connected, Run.
  Correction: the emulator can do Wireless debugging. It said "Not allowed" only because it had
  been switched on with a shell command, which skips the "Allow on this network?" prompt.
- ✅📱 The code typed into Quarry's notification pairs too, also when notifications were first
  allowed with *Allow Quarry's Notifications*.
- 🔧 Not yet checked: pairing another device by code or QR code; any of it on real hardware.
- ℹ️ Android 16+ shows debuggable apps a "not 16 KB compatible … Unknown error" warning
  for Quarry's libraries. They are 16 KB aligned (LOAD p_align 0x4000); the checker probably can't
  read them because they're stored compressed (`extractNativeLibs`, which Quarry needs).
- ✅📱 Phone portrait: the Projects page stacks the project selector above the settings
  and puts the build-system output away (the right sidebar button brings it back); turned
  sideways or on a wider screen it goes back to side by side. Checked both ways on the
  phone emulator. The settings panel is still a little wider than a phone and scrolls sideways.
- ✅📱 Devices and App Settings dialogs stay inside the free screen area (their title bar
  used to push the Close button under the gesture bar).

## Tablet round: running on this device, Git, shared folders, layout (2026-12-23)

Found by doing what a new user does, on the emulator at 2800x1752 with adb's port 5555 shortcut
turned off (`ADB_LOCAL_TRANSPORT_MAX_PORT=5553`), so only Wireless debugging was left.

- ✅📱 Enter in a code field pairs. It used to press Open Wireless Debugging, the dialog's first
  button, which closed the pairing screen and voided the code.
- ✅📱 Run uses the device Devices shows. Qt Creator lost wireless devices: it removed one when
  its name became known, and misread adb's list after it had been empty (now parsed by length).
- ✅📱 Paired devices reconnect after restarts and port changes, with retries (a TLS handshake
  fails now and then), and this device also when the network hides it: its ports are tried.
- ✅📱 File → **Open from Git Link** (also on Welcome): any https Git server, `owner/repo`,
  `git@` links (over ssh with a key in `~/.ssh`, else https), `/tree/<branch>/<folder>`. Checked with a public
  qmake repository cloned into Documents, built and run. Private repositories: checked with a
  local test server (wrong token, right token, *Stay signed in*); the token isn't written into
  the project. 🔧 Not checked against GitHub itself. What's opened becomes the active project.
- ✅📱 Quarry asks for file access once. Projects may live in Documents, Download…; they're built
  in `~/builds`, as shared folders allow neither programs nor symlinks.
- ✅ Release builds no longer download Android's lint tool (Qt patch 0017).
- ✅ Release builds install and run (reported from a Tab S12+, where the install failed with
  `INSTALL_PARSE_FAILED_NO_CERTIFICATES`): without a key of your own they are signed with the
  debug key, which is made if it's missing, so Debug and Release replace each other. Checked on
  the emulator with qmake: Run, Stop, Export APK, and Debug to Release and back. Bundles (.aab)
  still need your own key, and so do app stores.
- ✅ Menus are wide enough for their longest entry (Qt patch 0022); Projects → Add showed
  "D…g", "R…e", "Pr…le".
- 📱 Quarry on a Tab S12+ (in DeX) connected to the tablet itself and sent an app to it
  (2026-12-23, the user's build log).
- ✅📱 Layout follows turning, split screen, Display size and screen size while running. Narrow
  windows get an icon-only mode bar and no left sidebar. Every dialog stays on screen, above the
  keyboard, and scrolls when it can't fit. Qt patches 0018 and 0019 do their part for built apps.
- ✅ qmake subprojects whose .pro isn't named like its folder get packaged; apps with a window
  are preferred over command-line tools as the one to run.
- ✅📱 An upright phone shows Quarry edge to edge (the status bar's search field was too wide).
- ✅📱 From a clean Android install: Devices leads through turning on Developer options first
  (its page closes by itself until then), then Wireless debugging, step by step.
- ✅📱 Finger drags scroll settings pages and dialogs, wherever they start.
- ✅📱 Qt's shader cache ignores entries over 4 MB (patch 0020). The emulator's graphics driver
  returned ones that grew on every start, to 1.8 GB, until Quarry was killed for memory.
- ⚠️ Not checked: Assistant's folder picker and Ollama (started, set aside for this).
- ✅📱 Physical keyboard: keys go straight to Qt instead of through the on-screen keyboard's app
  first (Qt patch 0021), for apps built with Quarry too. Text typed while the focus moved could
  land in the next field, twice, or nowhere. Checked with fast typing, Tab, Shift+Tab, Space and
  shortcuts, with the on-screen keyboard showing or not. Input methods that compose characters
  (Chinese, Japanese, Korean, Vietnamese, Amharic) keep the old route. 🔧 Those not checked.
- ✅📱 Escape closes dialogs like Devices. It used to go to the editor and leave them open behind.

## Every menu item and button (0.2, 2026-12-24)

Done with `scripts/uitest.py` on the tablet emulator (Android 17), with a CMake Widgets project in Git.
It triggers each item, records and photographs what opens, watches the log for crashes and failed
checks, and closes it again. Items that act on text, files or processes were checked by their result.

- ✅ File, Edit, View, Build, Debug, Tools, Window and Help. The text actions were checked by what they
  did to a file (22 of them), the Build items by running each to its end.
- ✅ Debugging: break on main, step over, into and out, by instruction, continue, interrupt, detach,
  stop, abort.
- ✅ Buttons of the mode bar, editors, output panes, sidebar views, form editor, Projects, Help and
  Extensions, and every Preferences page.
- ✅ Leaving Quarry during a build: it finishes (QuarryWork.java, a foreground service).
- 🔧 Known: *View › Output › Maximize* logs a failed check when every mode is hidden; *Rewrap Paragraph*
  loses the `//` of a comment that is a single long line. Both are Qt Creator's own.
- Not tried: Gerrit, GitHub pull requests, extensions from the online
  store, FASTBuild, and actually accepting Google's license to install a platform.

## Light and dark (0.2.a2, 2026-12-24)

- ✅ A form with 45 kinds of controls: shown in both modes with the toolbar's switch, previewed in both,
  and compared with the same form built as an app. Switching doesn't change the .ui file.
- ✅ All 21 samples build on the device (16 KB emulator) and start in dark mode, survive the switch to
  light while running, and start in light mode.
- The emulator's `-gpu host` draws Qt Quick's images and Canvas as black boxes, in apps built with any
  version. The same APK is right with `-gpu swangle` and on real devices.
- 🔧 The preview is for Widgets forms. A Qt Quick interface has to be run to be seen.

## Pull Latest Version (0.2.a5, 2026-12-25)

On the emulator (Android 17), against a local Git server, by touch and with a keyboard:

- ✅ Local changes and the server's on the same lines, an image changed on both sides, a file changed here
  and deleted there: resolved one by one, then the files compared with what was chosen.
- ✅ *Later*, then Quarry reinstalled and started again: *Resolve Conflicts...* goes on from there.
- ✅ *Undo the Pull* in the middle of a merge: same commit, same changes as before.
- ✅ Own commits and uncommitted changes in conflict, one after the other, at phone size.
- ✅ A private repository: wrong token, right token, *Stay signed in*. No name set in Git: asked for it.
- ✅ *Stop* with a server that doesn't answer, and a server that can't be reached.
- ✅ A popped stash and a merge begun in the terminal, from a file's and the project's menu. Light and dark.
- ✅ `tests/gitupdate`, 34 cases on the Mac with real repositories: also rebase, a replaced branch (force
  push), clones without history, submodules, and being killed right after the changes were set aside.
- ✅ A public repository on GitHub: cloned, set back by one commit, changed, pulled.
- 🔧 Not checked: conflicts of a rebase or cherry-pick begun by hand, a private repository on GitHub, SSH, repositories on an SD card or in Documents, a real device.

## Steadier and quicker, with an app of 47 forms (0.2.a6, 2026-12-25)

An expense tracker was made in Quarry the way one would by hand (it isn't in this repository): 47 forms put together with a mouse from the widget box, most of them used
as widgets in others, code behind each, one class for the business logic. What got in the way was fixed.
On the emulator (Android 17):

- ✅ *New Component...*, *My Components*, components inside components, renaming, property values, sizes, icons
  from the project's resources, grids, scroll areas with pages. All forms compared with their plan.
- ✅ The app built, run and used: expenses added, reports, budgets, settings; phone and tablet size, upright
  and lying.
- ✅ Changing one source file and running: 170 s before, 18 s now.
- ✅ Every dialog of Qt (files, colors, fonts, messages, input, progress, printing) at the display scales
  1.0, 1.33, 1.5, 1.75 and 2.0, and at phone size: nothing cut off.
- ✅ Quarry killed while in front, while starting, and updated while a project was open: the project, the
  files and unsaved text come back.
- ✅ Quarry started in small windows with a title bar (Android 15): the right size every time.
- ✅ Windows of apps that draw behind the system bars, with DeX's title bar imitated: nothing cut off.
- ✅ All 21 samples in Qt Widgets and three in Qt Quick, built on the device with the new Qt and ninja, and
  started.
- ✅ The published 0.2.a5 with an open project, updated to this version on Android 16 with 16 KB pages: the
  project is open again, builds and runs.
- 🔧 Not checked: a real device, DeX itself, touch with 120 Hz. Debugging wasn't tried again.
