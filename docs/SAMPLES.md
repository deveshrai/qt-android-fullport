# Samples: Qt examples built and run on-device

Every example of the Qt modules QtIDE ships, built **on the device** with QtIDE's
toolchain (`scripts/samples.py`), then installed, launched and checked for crashes.

Examples: 277. Build: OK 245, SKIP 32.
Run: EXITED 11, RUNNING 237.

RUNNING: the app was alive 8 s after launch with no crash or ANR (screenshots in
`build/sample-shots`). EXITED: console examples that finish by themselves, with no crash.

Skip reasons:

- `not-for-android`: the example's CMake rejects Android, or it is Direct3D/Metal-only
  (Qt adds those only on Windows/Apple), or it needs a desktop process model (D-Bus peers).
- `needs:<Module>`: a module this Qt does not ship for Android (DBus, Designer).
- `qt-feature:sctp`: SCTP is off in standard Qt builds too.
- `no-app`: the CMake project only builds a plugin/QML module; the Java/Kotlin variants
  of the Android examples are Android Studio projects.
- `upstream:example-outdated`: fails the same way against the official Qt 6.12.0 SDK.

The `qtquickview` and `qtabstract*model` CMake targets show an empty Qt activity: they
are the QML halves of Android Studio examples that embed them through QtQuickView.

| Example | Build | Time (s) | Run | Notes |
|---|---|---|---|---|
| `qtbase/examples/corelib/bindableproperties` | OK | 138 | RUNNING, RUNNING |  |
| `qtbase/examples/corelib/ipc/localfortuneclient` | OK | 46 | RUNNING |  |
| `qtbase/examples/corelib/ipc/localfortuneserver` | OK | 38 | RUNNING |  |
| `qtbase/examples/corelib/ipc/sharedmemory` | OK | 38 | RUNNING |  |
| `qtbase/examples/corelib/mimetypes/mimetypebrowser` | OK | 44 | RUNNING |  |
| `qtbase/examples/corelib/platform/androidlanguageexchange` | OK | 73 | RUNNING |  |
| `qtbase/examples/corelib/platform/androidnotifier` | OK | 40 | RUNNING |  |
| `qtbase/examples/corelib/serialization/cbordump` | SKIP | 2 | — | not-for-android |
| `qtbase/examples/corelib/serialization/convert` | SKIP | 2 | — | not-for-android |
| `qtbase/examples/corelib/serialization/savegame` | SKIP | 1 | — | not-for-android |
| `qtbase/examples/corelib/serialization/streambookmarks` | OK | 41 | RUNNING |  |
| `qtbase/examples/corelib/threads/mandelbrot` | OK | 40 | RUNNING |  |
| `qtbase/examples/corelib/threads/queuedcustomtype` | OK | 36 | RUNNING |  |
| `qtbase/examples/corelib/threads/semaphores` | SKIP | 2 | — | not-for-android |
| `qtbase/examples/corelib/threads/waitconditions` | SKIP | 2 | — | not-for-android |
| `qtbase/examples/corelib/time/calendarbackendplugin` | OK | 24 | EXITED |  |
| `qtbase/examples/corelib/tools/contiguouscache` | OK | 37 | RUNNING |  |
| `qtbase/examples/dbus/chat` | SKIP | 4 | — | needs:DBus |
| `qtbase/examples/dbus/complexpingpong` | SKIP | 1 | — | not-for-android |
| `qtbase/examples/dbus/pingpong` | SKIP | 2 | — | not-for-android |
| `qtbase/examples/dbus/remotecontrolledcar` | SKIP | 3 | — | needs:DBus |
| `qtbase/examples/gui/rasterwindow` | OK | 44 | RUNNING |  |
| `qtbase/examples/gui/rhiwindow` | OK | 39 | RUNNING |  |
| `qtbase/examples/network/blockingfortuneclient` | OK | 49 | RUNNING |  |
| `qtbase/examples/network/broadcastreceiver` | OK | 37 | RUNNING |  |
| `qtbase/examples/network/broadcastsender` | OK | 45 | RUNNING |  |
| `qtbase/examples/network/dnslookup` | SKIP | 3 | — | not-for-android |
| `qtbase/examples/network/fortuneclient` | OK | 45 | RUNNING |  |
| `qtbase/examples/network/fortuneserver` | OK | 48 | RUNNING |  |
| `qtbase/examples/network/http` | OK | 48 | RUNNING |  |
| `qtbase/examples/network/multicastreceiver` | OK | 46 | RUNNING |  |
| `qtbase/examples/network/multicastsender` | OK | 51 | RUNNING |  |
| `qtbase/examples/network/multistreamclient` | SKIP | 24 | — | qt-feature:sctp |
| `qtbase/examples/network/multistreamserver` | SKIP | 15 | — | qt-feature:sctp |
| `qtbase/examples/network/network-chat` | OK | 47 | RUNNING |  |
| `qtbase/examples/network/rsslisting` | OK | 49 | RUNNING |  |
| `qtbase/examples/network/securesocketclient` | OK | 52 | RUNNING |  |
| `qtbase/examples/network/secureudpclient` | OK | 53 | RUNNING |  |
| `qtbase/examples/network/secureudpserver` | OK | 73 | RUNNING |  |
| `qtbase/examples/network/threadedfortuneserver` | OK | 60 | RUNNING |  |
| `qtbase/examples/network/torrent` | OK | 105 | RUNNING |  |
| `qtbase/examples/opengl/2dpainting` | OK | 44 | RUNNING |  |
| `qtbase/examples/opengl/cube` | OK | 39 | RUNNING |  |
| `qtbase/examples/opengl/hellogl2` | OK | 46 | RUNNING |  |
| `qtbase/examples/opengl/hellogles3` | OK | 36 | RUNNING |  |
| `qtbase/examples/opengl/openglwindow` | OK | 35 | RUNNING |  |
| `qtbase/examples/opengl/stereoqopenglwidget` | OK | 39 | RUNNING |  |
| `qtbase/examples/opengl/textures` | OK | 44 | RUNNING |  |
| `qtbase/examples/qtconcurrent/imagescaling` | OK | 55 | RUNNING |  |
| `qtbase/examples/qtconcurrent/primecounter` | OK | 38 | RUNNING |  |
| `qtbase/examples/qtconcurrent/wordcount` | OK | 39 | RUNNING |  |
| `qtbase/examples/qtestlib/tutorial1` | OK | 37 | EXITED |  |
| `qtbase/examples/qtestlib/tutorial2` | OK | 36 | EXITED |  |
| `qtbase/examples/qtestlib/tutorial3` | OK | 42 | EXITED |  |
| `qtbase/examples/qtestlib/tutorial4` | OK | 44 | EXITED |  |
| `qtbase/examples/qtestlib/tutorial5` | OK | 43 | EXITED |  |
| `qtbase/examples/sql/books` | OK | 39 | RUNNING |  |
| `qtbase/examples/sql/cachedtable` | OK | 35 | RUNNING |  |
| `qtbase/examples/sql/drilldown` | OK | 58 | RUNNING |  |
| `qtbase/examples/sql/masterdetail` | OK | 36 | RUNNING |  |
| `qtbase/examples/sql/querymodel` | OK | 37 | RUNNING |  |
| `qtbase/examples/sql/relationaltablemodel` | OK | 40 | RUNNING |  |
| `qtbase/examples/sql/sqlbrowser` | OK | 45 | RUNNING |  |
| `qtbase/examples/sql/sqlwidgetmapper` | OK | 35 | RUNNING |  |
| `qtbase/examples/sql/tablemodel` | OK | 34 | RUNNING |  |
| `qtbase/examples/vulkan/hellovulkancubes` | OK | 45 | RUNNING |  |
| `qtbase/examples/vulkan/hellovulkantriangle` | OK | 34 | RUNNING |  |
| `qtbase/examples/vulkan/hellovulkanwidget` | OK | 40 | RUNNING |  |
| `qtbase/examples/widgets/animation/easing` | OK | 46 | RUNNING |  |
| `qtbase/examples/widgets/desktop/screenshot` | OK | 43 | RUNNING |  |
| `qtbase/examples/widgets/desktop/systray` | OK | 36 | RUNNING |  |
| `qtbase/examples/widgets/dialogs/licensewizard` | OK | 42 | RUNNING |  |
| `qtbase/examples/widgets/dialogs/standarddialogs` | OK | 37 | RUNNING |  |
| `qtbase/examples/widgets/dialogs/tabdialog` | OK | 43 | RUNNING |  |
| `qtbase/examples/widgets/dialogs/trivialwizard` | OK | 39 | RUNNING |  |
| `qtbase/examples/widgets/draganddrop/draggableicons` | OK | 41 | RUNNING |  |
| `qtbase/examples/widgets/draganddrop/draggabletext` | OK | 41 | RUNNING |  |
| `qtbase/examples/widgets/draganddrop/dropsite` | OK | 37 | RUNNING |  |
| `qtbase/examples/widgets/gallery` | OK | 38 | RUNNING |  |
| `qtbase/examples/widgets/gestures/imagegestures` | OK | 40 | RUNNING |  |
| `qtbase/examples/widgets/graphicsview/basicgraphicslayouts` | OK | 26 | RUNNING |  |
| `qtbase/examples/widgets/graphicsview/chip` | OK | 29 | RUNNING |  |
| `qtbase/examples/widgets/graphicsview/collidingmice` | OK | 41 | RUNNING |  |
| `qtbase/examples/widgets/graphicsview/diagramscene` | OK | 54 | RUNNING |  |
| `qtbase/examples/widgets/graphicsview/dragdroprobot` | OK | 35 | RUNNING |  |
| `qtbase/examples/widgets/graphicsview/elasticnodes` | OK | 42 | RUNNING |  |
| `qtbase/examples/widgets/graphicsview/simpleanchorlayout` | OK | 41 | RUNNING |  |
| `qtbase/examples/widgets/itemviews/addressbook` | OK | 50 | RUNNING |  |
| `qtbase/examples/widgets/itemviews/basicsortfiltermodel` | OK | 37 | RUNNING |  |
| `qtbase/examples/widgets/itemviews/combowidgetmapper` | OK | 42 | RUNNING |  |
| `qtbase/examples/widgets/itemviews/customsortfiltermodel` | OK | 42 | RUNNING |  |
| `qtbase/examples/widgets/itemviews/editabletreemodel` | OK | 146 | RUNNING, EXITED |  |
| `qtbase/examples/widgets/itemviews/fetchmore` | OK | 60 | RUNNING |  |
| `qtbase/examples/widgets/itemviews/frozencolumn` | OK | 44 | RUNNING |  |
| `qtbase/examples/widgets/itemviews/simpletreemodel` | OK | 144 | RUNNING, EXITED |  |
| `qtbase/examples/widgets/itemviews/spreadsheet` | OK | 64 | RUNNING |  |
| `qtbase/examples/widgets/itemviews/stardelegate` | OK | 60 | RUNNING |  |
| `qtbase/examples/widgets/layouts/basiclayouts` | OK | 48 | RUNNING |  |
| `qtbase/examples/widgets/layouts/flowlayout` | OK | 48 | RUNNING |  |
| `qtbase/examples/widgets/mainwindows/menus` | OK | 47 | RUNNING |  |
| `qtbase/examples/widgets/painting/affine` | OK | 59 | RUNNING |  |
| `qtbase/examples/widgets/painting/basicdrawing` | OK | 49 | RUNNING |  |
| `qtbase/examples/widgets/painting/composition` | OK | 42 | RUNNING |  |
| `qtbase/examples/widgets/painting/deform` | OK | 42 | RUNNING |  |
| `qtbase/examples/widgets/painting/gradients` | OK | 53 | RUNNING |  |
| `qtbase/examples/widgets/painting/imagecomposition` | OK | 45 | RUNNING |  |
| `qtbase/examples/widgets/painting/painterpaths` | OK | 45 | RUNNING |  |
| `qtbase/examples/widgets/painting/pathstroke` | OK | 50 | RUNNING |  |
| `qtbase/examples/widgets/painting/transformations` | OK | 38 | RUNNING |  |
| `qtbase/examples/widgets/rhi/cuberhiwidget` | OK | 41 | RUNNING |  |
| `qtbase/examples/widgets/rhi/simplerhiwidget` | OK | 37 | RUNNING |  |
| `qtbase/examples/widgets/richtext/orderform` | OK | 47 | RUNNING |  |
| `qtbase/examples/widgets/richtext/syntaxhighlighter` | OK | 44 | RUNNING |  |
| `qtbase/examples/widgets/tools/completer` | OK | 39 | RUNNING |  |
| `qtbase/examples/widgets/tools/customcompleter` | OK | 39 | RUNNING |  |
| `qtbase/examples/widgets/tools/regularexpression` | OK | 39 | RUNNING |  |
| `qtbase/examples/widgets/tools/treemodelcompleter` | OK | 38 | RUNNING |  |
| `qtbase/examples/widgets/tools/undoframework` | OK | 43 | RUNNING |  |
| `qtbase/examples/widgets/touch/knobs` | OK | 35 | RUNNING |  |
| `qtbase/examples/widgets/tutorials/modelview/1_readonly` | OK | 36 | RUNNING |  |
| `qtbase/examples/widgets/tutorials/modelview/2_formatting` | OK | 36 | RUNNING |  |
| `qtbase/examples/widgets/tutorials/modelview/3_changingmodel` | OK | 36 | RUNNING |  |
| `qtbase/examples/widgets/tutorials/modelview/4_headers` | OK | 35 | RUNNING |  |
| `qtbase/examples/widgets/tutorials/modelview/5_edit` | OK | 36 | RUNNING |  |
| `qtbase/examples/widgets/tutorials/modelview/6_treeview` | OK | 35 | RUNNING |  |
| `qtbase/examples/widgets/tutorials/modelview/7_selections` | OK | 36 | RUNNING |  |
| `qtbase/examples/widgets/tutorials/notepad` | OK | 37 | RUNNING |  |
| `qtbase/examples/widgets/tutorials/widgets/childwidget` | OK | 39 | RUNNING |  |
| `qtbase/examples/widgets/tutorials/widgets/nestedlayouts` | OK | 40 | RUNNING |  |
| `qtbase/examples/widgets/tutorials/widgets/toplevel` | OK | 40 | RUNNING |  |
| `qtbase/examples/widgets/tutorials/widgets/windowlayout` | OK | 39 | RUNNING |  |
| `qtbase/examples/widgets/widgets/analogclock` | OK | 35 | RUNNING |  |
| `qtbase/examples/widgets/widgets/calculator` | OK | 36 | RUNNING |  |
| `qtbase/examples/widgets/widgets/calendarwidget` | OK | 36 | RUNNING |  |
| `qtbase/examples/widgets/widgets/lineedits` | OK | 34 | RUNNING |  |
| `qtbase/examples/widgets/widgets/scribble` | OK | 38 | RUNNING |  |
| `qtbase/examples/widgets/widgets/shapedclock` | OK | 31 | RUNNING |  |
| `qtbase/examples/widgets/widgets/shortcuteditor` | OK | 39 | RUNNING |  |
| `qtbase/examples/widgets/widgets/sliders` | OK | 36 | RUNNING |  |
| `qtbase/examples/widgets/widgets/spinboxes` | OK | 35 | RUNNING |  |
| `qtbase/examples/widgets/widgets/tablet` | OK | 44 | RUNNING |  |
| `qtbase/examples/widgets/widgets/windowflags` | OK | 37 | RUNNING |  |
| `qtbase/examples/xml/dombookmarks` | OK | 39 | RUNNING |  |
| `qtdeclarative/examples/core/permissions` | OK | 61 | RUNNING |  |
| `qtdeclarative/examples/platforms/android/models/qtabstractitemmodel` | OK | 53 | RUNNING |  |
| `qtdeclarative/examples/platforms/android/models/qtabstractitemmodel_java` | SKIP | 2 | — | no-app |
| `qtdeclarative/examples/platforms/android/models/qtabstractlistmodel` | OK | 52 | RUNNING |  |
| `qtdeclarative/examples/platforms/android/models/qtabstractlistmodel_kotlin` | SKIP | 2 | — | no-app |
| `qtdeclarative/examples/platforms/android/qtquickview` | OK | 59 | RUNNING |  |
| `qtdeclarative/examples/platforms/android/qtquickview_java` | SKIP | 2 | — | no-app |
| `qtdeclarative/examples/platforms/android/qtquickview_kotlin` | SKIP | 1 | — | no-app |
| `qtdeclarative/examples/qml/tutorials/extending-qml/chapter1-basics` | OK | 54 | RUNNING |  |
| `qtdeclarative/examples/qml/tutorials/extending-qml/chapter2-methods` | OK | 54 | RUNNING |  |
| `qtdeclarative/examples/qml/tutorials/extending-qml/chapter3-bindings` | OK | 54 | RUNNING |  |
| `qtdeclarative/examples/qml/tutorials/extending-qml/chapter4-customPropertyTypes` | OK | 53 | RUNNING |  |
| `qtdeclarative/examples/qml/tutorials/extending-qml/chapter5-listproperties` | OK | 53 | RUNNING |  |
| `qtdeclarative/examples/qml/tutorials/extending-qml/chapter6-plugins` | OK | 58 | RUNNING |  |
| `qtdeclarative/examples/qml/tutorials/extending-qml-advanced/advanced1-Base-project` | SKIP | 2 | — | not-for-android |
| `qtdeclarative/examples/qml/tutorials/extending-qml-advanced/advanced2-Inheritance-and-coercion` | SKIP | 1 | — | not-for-android |
| `qtdeclarative/examples/qml/tutorials/extending-qml-advanced/advanced3-Default-properties` | SKIP | 2 | — | not-for-android |
| `qtdeclarative/examples/qml/tutorials/extending-qml-advanced/advanced4-Grouped-properties` | OK | 50 | EXITED |  |
| `qtdeclarative/examples/qml/tutorials/extending-qml-advanced/advanced5-Attached-properties` | OK | 51 | EXITED |  |
| `qtdeclarative/examples/qml/tutorials/extending-qml-advanced/advanced6-Property-value-source` | OK | 52 | RUNNING |  |
| `qtdeclarative/examples/qml/tutorials/extending-qml-advanced/advanced7-Foreign-objects-integration` | OK | 63 | RUNNING |  |
| `qtdeclarative/examples/qmlcompiler/tutorials/helloworld/chapter1` | SKIP | 14 | — | no-app |
| `qtdeclarative/examples/qmlcompiler/tutorials/helloworld/chapter2` | SKIP | 13 | — | no-app |
| `qtdeclarative/examples/qmlcompiler/tutorials/helloworld/chapter3` | SKIP | 12 | — | upstream:example-outdated |
| `qtdeclarative/examples/quick/advancedtext` | OK | 58 | RUNNING |  |
| `qtdeclarative/examples/quick/animation` | OK | 111 | RUNNING |  |
| `qtdeclarative/examples/quick/canvas` | OK | 96 | RUNNING |  |
| `qtdeclarative/examples/quick/customitems/dialcontrol` | OK | 54 | RUNNING |  |
| `qtdeclarative/examples/quick/customitems/flipable` | OK | 49 | RUNNING |  |
| `qtdeclarative/examples/quick/customitems/painteditem` | OK | 69 | RUNNING |  |
| `qtdeclarative/examples/quick/draganddrop` | OK | 93 | RUNNING |  |
| `qtdeclarative/examples/quick/embeddedinwidgets` | OK | 58 | RUNNING |  |
| `qtdeclarative/examples/quick/flexboxlayout` | OK | 54 | RUNNING |  |
| `qtdeclarative/examples/quick/imageelements` | OK | 106 | RUNNING |  |
| `qtdeclarative/examples/quick/imageprovider` | SKIP | 16 | — | no-app |
| `qtdeclarative/examples/quick/imageresponseprovider` | SKIP | 15 | — | no-app |
| `qtdeclarative/examples/quick/itemvariablerefreshrate` | OK | 53 | RUNNING |  |
| `qtdeclarative/examples/quick/keyinteraction` | OK | 64 | RUNNING |  |
| `qtdeclarative/examples/quick/layouts` | OK | 53 | RUNNING |  |
| `qtdeclarative/examples/quick/localstorage` | OK | 64 | RUNNING |  |
| `qtdeclarative/examples/quick/models/abstractitemmodel` | OK | 49 | RUNNING |  |
| `qtdeclarative/examples/quick/models/objectlistmodel` | OK | 57 | RUNNING |  |
| `qtdeclarative/examples/quick/models/stringlistmodel` | OK | 44 | RUNNING |  |
| `qtdeclarative/examples/quick/models/threadedfetchmore` | OK | 61 | RUNNING |  |
| `qtdeclarative/examples/quick/models/threadedsonglist` | OK | 73 | RUNNING |  |
| `qtdeclarative/examples/quick/mousearea` | OK | 56 | RUNNING |  |
| `qtdeclarative/examples/quick/multieffect/itemswitcher` | OK | 109 | RUNNING |  |
| `qtdeclarative/examples/quick/multieffect/neumorphicpanel` | OK | 89 | RUNNING |  |
| `qtdeclarative/examples/quick/multieffect/testbed` | OK | 120 | RUNNING |  |
| `qtdeclarative/examples/quick/particles/affectors` | OK | 76 | RUNNING |  |
| `qtdeclarative/examples/quick/particles/emitters` | OK | 85 | RUNNING |  |
| `qtdeclarative/examples/quick/particles/imageparticle` | OK | 87 | RUNNING |  |
| `qtdeclarative/examples/quick/particles/system` | OK | 80 | RUNNING |  |
| `qtdeclarative/examples/quick/pointerhandlers` | OK | 150 | RUNNING |  |
| `qtdeclarative/examples/quick/positioners` | OK | 77 | RUNNING |  |
| `qtdeclarative/examples/quick/quick-accessibility` | OK | 51 | RUNNING |  |
| `qtdeclarative/examples/quick/quickshapes/shapes` | OK | 157 | RUNNING |  |
| `qtdeclarative/examples/quick/quickshapes/weatherforecast` | OK | 41 | RUNNING |  |
| `qtdeclarative/examples/quick/quickwidgets/qmlpreviewer` | OK | 77 | RUNNING |  |
| `qtdeclarative/examples/quick/quickwidgets/qquickwidgetversuswindow_opengl` | OK | 58 | RUNNING |  |
| `qtdeclarative/examples/quick/quickwidgets/quickwidget` | OK | 48 | RUNNING |  |
| `qtdeclarative/examples/quick/rendercontrol/rendercontrol_d3d11` | SKIP | 16 | — | not-for-android |
| `qtdeclarative/examples/quick/rendercontrol/rendercontrol_opengl` | OK | 58 | RUNNING |  |
| `qtdeclarative/examples/quick/rendercontrol/rendercontrol_rhi` | OK | 52 | RUNNING |  |
| `qtdeclarative/examples/quick/responsivelayouts` | OK | 53 | RUNNING |  |
| `qtdeclarative/examples/quick/scenegraph/customgeometry` | OK | 55 | RUNNING |  |
| `qtdeclarative/examples/quick/scenegraph/custommaterial` | OK | 53 | RUNNING |  |
| `qtdeclarative/examples/quick/scenegraph/customrendernode` | OK | 64 | RUNNING |  |
| `qtdeclarative/examples/quick/scenegraph/d3d11underqml` | SKIP | 20 | — | not-for-android |
| `qtdeclarative/examples/quick/scenegraph/graph` | OK | 60 | RUNNING |  |
| `qtdeclarative/examples/quick/scenegraph/metaltextureimport` | SKIP | 28 | — | not-for-android |
| `qtdeclarative/examples/quick/scenegraph/metalunderqml` | SKIP | 18 | — | not-for-android |
| `qtdeclarative/examples/quick/scenegraph/openglunderqml` | OK | 53 | RUNNING |  |
| `qtdeclarative/examples/quick/scenegraph/rhitextureitem` | OK | 67 | RUNNING |  |
| `qtdeclarative/examples/quick/scenegraph/rhiunderqml` | OK | 55 | RUNNING |  |
| `qtdeclarative/examples/quick/scenegraph/threadedanimation` | OK | 54 | RUNNING |  |
| `qtdeclarative/examples/quick/scenegraph/twotextureproviders` | OK | 54 | RUNNING |  |
| `qtdeclarative/examples/quick/scenegraph/vulkantextureimport` | OK | 68 | RUNNING |  |
| `qtdeclarative/examples/quick/scenegraph/vulkanunderqml` | OK | 67 | RUNNING |  |
| `qtdeclarative/examples/quick/shadereffects` | OK | 59 | RUNNING |  |
| `qtdeclarative/examples/quick/tableview/gameoflife` | OK | 65 | RUNNING |  |
| `qtdeclarative/examples/quick/tableview/pixelator` | OK | 55 | RUNNING |  |
| `qtdeclarative/examples/quick/text` | OK | 87 | RUNNING |  |
| `qtdeclarative/examples/quick/tutorials/dynamicview/dynamicview1` | OK | 50 | RUNNING |  |
| `qtdeclarative/examples/quick/tutorials/dynamicview/dynamicview2` | OK | 48 | RUNNING |  |
| `qtdeclarative/examples/quick/tutorials/dynamicview/dynamicview3` | OK | 49 | RUNNING |  |
| `qtdeclarative/examples/quick/tutorials/dynamicview/dynamicview4` | OK | 54 | RUNNING |  |
| `qtdeclarative/examples/quick/tutorials/samegame/samegame1` | OK | 54 | RUNNING |  |
| `qtdeclarative/examples/quick/tutorials/samegame/samegame2` | OK | 55 | RUNNING |  |
| `qtdeclarative/examples/quick/tutorials/samegame/samegame3` | OK | 56 | RUNNING |  |
| `qtdeclarative/examples/quick/tutorials/samegame/samegame4` | OK | 60 | RUNNING |  |
| `qtdeclarative/examples/quick/vectorimage` | OK | 14 | RUNNING |  |
| `qtdeclarative/examples/quick/views` | OK | 128 | RUNNING |  |
| `qtdeclarative/examples/quick/window` | OK | 88 | RUNNING |  |
| `qtdeclarative/examples/quickcontrols/attachedstyleproperties` | OK | 87 | RUNNING |  |
| `qtdeclarative/examples/quickcontrols/chattutorial/chapter1` | OK | 41 | RUNNING |  |
| `qtdeclarative/examples/quickcontrols/chattutorial/chapter2` | OK | 47 | RUNNING |  |
| `qtdeclarative/examples/quickcontrols/chattutorial/chapter3` | OK | 59 | RUNNING |  |
| `qtdeclarative/examples/quickcontrols/chattutorial/chapter4` | OK | 73 | RUNNING |  |
| `qtdeclarative/examples/quickcontrols/chattutorial/chapter5` | OK | 75 | RUNNING |  |
| `qtdeclarative/examples/quickcontrols/contactlist` | OK | 72 | RUNNING |  |
| `qtdeclarative/examples/quickcontrols/eventcalendar` | OK | 82 | RUNNING |  |
| `qtdeclarative/examples/quickcontrols/filesystemexplorer` | SKIP | 3 | — | not-for-android |
| `qtdeclarative/examples/quickcontrols/flatstyle` | OK | 94 | RUNNING |  |
| `qtdeclarative/examples/quickcontrols/gallery` | OK | 156 | RUNNING |  |
| `qtdeclarative/examples/quickcontrols/imagine/automotive` | OK | 68 | RUNNING |  |
| `qtdeclarative/examples/quickcontrols/ios/todolist` | OK | 79 | EXITED |  |
| `qtdeclarative/examples/quickcontrols/spreadsheets` | OK | 101 | RUNNING |  |
| `qtdeclarative/examples/quickcontrols/tableofcontents` | OK | 63 | RUNNING |  |
| `qtdeclarative/examples/quickcontrols/texteditor` | OK | 65 | RUNNING |  |
| `qtdeclarative/examples/quickcontrols/wearable` | OK | 160 | RUNNING |  |
| `qtdeclarative/examples/stylekit/stylekitcontrols` | OK | 72 | RUNNING |  |
| `qtdeclarative/examples/stylekit/stylekitcustomdelegates` | OK | 61 | RUNNING |  |
| `qtdeclarative/examples/stylekit/stylekitwidgets` | OK | 46 | RUNNING |  |
| `qtsvg/examples/svg/svgviewer` | OK | 47 | RUNNING |  |
| `qt5compat/examples/core5/widgets/tools/codecs` | OK | 48 | RUNNING |  |
| `qttools/examples/assistant/remotecontrol` | OK | 38 | RUNNING |  |
| `qttools/examples/assistant/simpletextviewer` | OK | 44 | RUNNING |  |
| `qttools/examples/designer/calculatorbuilder` | OK | 50 | RUNNING |  |
| `qttools/examples/designer/calculatorform` | OK | 58 | RUNNING |  |
| `qttools/examples/designer/calculatorform_mi` | OK | 56 | RUNNING |  |
| `qttools/examples/designer/containerextension` | SKIP | 6 | — | needs:Designer |
| `qttools/examples/designer/customwidgetplugin` | SKIP | 20 | — | no-app |
| `qttools/examples/designer/taskmenuextension` | SKIP | 4 | — | needs:Designer |
| `qttools/examples/help/contextsensitivehelp` | OK | 57 | RUNNING |  |
| `qttools/examples/linguist/arrowpad` | OK | 64 | RUNNING |  |
| `qttools/examples/linguist/localizedclock` | OK | 67 | RUNNING, RUNNING, RUNNING |  |
| `qttools/examples/linguist/localizedclock-idbased` | OK | 86 | RUNNING |  |
| `qttools/examples/linguist/localizedclock-switchlocale` | OK | 80 | RUNNING |  |
| `qttools/examples/linguist/trollprint` | OK | 65 | RUNNING |  |
| `qttools/examples/uitools/textfinder` | OK | 47 | RUNNING |  |
| `qttasktree/examples/tasktree/demo` | OK | 52 | RUNNING |  |
| `qttasktree/examples/tasktree/imagescaling` | OK | 77 | RUNNING |  |
| `qttasktree/examples/tasktree/trafficlight` | OK | 55 | RUNNING |  |
