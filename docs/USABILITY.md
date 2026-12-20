# QtIDE usability checklist

"Fully usable" means a developer can do all of this in Qt Creator on the tablet, from the UI,
with no scripts. Each item is checked on the emulator first, then on real hardware.

Legend: ✅ verified · 🔧 in progress · ⬜ not yet checked · ❌ known broken

## Start-up and setup
- ✅ Install the APK, first launch unpacks the Toolchain Set, Qt, NDK and SDK
- ✅ Plugins load; tools are detected (clang, clangd, ninja, cmake)
- ⬜ Android kit "Qt 6.12.0 for Android (QtIDE)" auto-created and valid (no red marks)
- ⬜ Preferences → Android: SDK, NDK and JDK all show green
- ⬜ Settings persist across restarts (QSQLITE settings database)
- ⬜ No first-run noise: Lua language-server plugin errors, the "Link with Qt" prompt

## Projects
- ⬜ File → New Project → Qt Widgets / Qt Quick application (CMake) → builds
- ⬜ Open an existing CMake project, and a qmake project
- ⬜ Welcome → Examples lists the bundled Qt examples and opens them
- ⬜ File dialogs: navigate $HOME/projects and shared storage (/sdcard)

## Editing
- ⬜ C++ editing with clangd: completion, diagnostics, follow symbol
- ⬜ QML editing with qmlls
- ⬜ Soft keyboard input in the editor; hardware keyboard shortcuts (Ctrl+S, Ctrl+B, Ctrl+R)
- ⬜ Touch: scroll, select, context menus (long press), resize splitters

## Build, deploy, run
- ⬜ Build (Ctrl+B) produces an APK; Compile Output and Issues panes work
- ⬜ Deploy: install the APK on the same device (PackageInstaller session or adb over
  wireless debugging to localhost)
- ⬜ Run: the app launches; Application Output shows its logcat
- ⬜ Clean, rebuild, and switching build configurations

## Tools
- ⬜ Integrated terminal: bash with the toolchain environment, colours, keyboard input
- ⬜ Git: status, diff, commit, clone (over HTTPS)
- ⬜ Debugging: breakpoints, stepping and locals with lldb/lldb-server on the same device

## Look and feel
- ⬜ Consistent scaling and fonts (no oversized status/pane bars)
- ⬜ Menus reachable (the menu bar on Android)
- ⬜ Rotation, split screen and resizing; dark theme
