# QtIDE usability checklist

"Fully usable" means a developer can do all of this in Qt Creator on the tablet, from the UI,
with no scripts. Each item is checked on the emulator first, then on real hardware.

Legend: ✅ verified (emulator; 📱 = also on a Galaxy Tab SM-X840, Android 17) · 🔧 works with caveats · ⬜ not yet checked · ❌ known broken

## Start-up and setup
- ✅ Install the APK, first launch unpacks the Toolchain Set, Qt, NDK, SDK and docs
- ✅ Plugins load with no errors; tools are detected (clang, clangd, ninja, cmake)
- 🔧 Android kit "Qt 6.12.0 for Android arm64-v8a" auto-created and usable. Both kits show a
  warning triangle (not yet investigated); a host-toolchain kit "arm-linux-android-elf-64bit"
  is also created and is pre-selected in the wizard
- ⬜ Preferences → Android: SDK, NDK and JDK all show green
- ✅ Settings, recent projects and the open session persist (saved whenever the app goes to the
  background; Android kills apps rather than letting them exit). Last session is restored
- ✅ No first-run noise (Lua language-server errors and the "Link with Qt" prompt are gone)

## Projects
- ✅ File → New Project → Qt Widgets Application (CMake) → configures and builds
  (docs/qtide-build-from-ide.png); default location ~/projects
- ✅ File → Open Project with Qt's own file dialog (Android's picker can't see app files)
- ✅ Welcome → Examples lists 240 bundled Qt examples with thumbnails; Help shows the docs
- ⬜ Qt Quick application template; qmake projects
- ⬜ File dialogs on shared storage (/sdcard) — needs the storage permission flow

## Editing
- ✅ clangd: semantic highlighting and live diagnostics
- ⬜ Completion, follow symbol; QML editing with qmlls
- 🔧 Soft keyboard: works; dialogs are moved above the keyboard. Hardware keyboard shortcuts
  not yet checked
- ✅ Touch: long press opens context menus; Back closes the top popup/dialog/extra window
- ⬜ Splitter resizing by touch

## Build, deploy, run
- ✅ Build produces an APK; Compile Output and Issues panes work (~2 min for a Widgets app)
- ✅ Deploy to the same tablet: Tools → Android → Connect This Device (Wireless Debugging).
  Pair once with the pairing code; afterwards the IDE reconnects to the last address at start.
  Termux's adb has no mDNS, so the port shown under "IP address & Port" is typed in
- ✅📱 Run: the app installs and launches on the tablet (docs/qtide-run-from-ide.png).
  Real tablet in DeX: Examples → Calqlatr → configure → build (1m36s) → pair/connect →
  Run; the app opens in its own window next to the IDE (docs/qtide-tablet-dex-run.png)
- ✅📱 Application Output shows the app's logcat
- ⬜ Clean, rebuild, switching build configurations

## Tools
- ✅ Integrated terminal: bash in the project dir with the toolchain environment, colours,
  soft-keyboard input (git, cmake, ls --color checked). Font: Source Code Pro from next build
- 🔧 Git: works from the terminal (init/status); Qt Creator's Git UI not yet checked
- ⬜ Debugging: breakpoints, stepping and locals with lldb/lldb-server on the same device

## Look and feel
- ✅ Menu bar drawn by Qt (Android has no action bar for it)
- 🔧 Scaling: dialogs and editor text are large, the mode bar and pane labels small
- ⬜ Rotation, split screen and resizing; dark theme

## Fixed along the way
- Crash: Android aborts ("deadlock protector") when the IDE repaints while Android waits on it
  during pause — the background settings save is deferred
- Crash on Run: `RunControl::aspectData<T>()` used dynamic_cast across plugin libraries;
  Android loads plugins RTLD_LOCAL and typeinfo without a key function is per-library
- "Android build SDK version is not defined": sdkmanager (cmdline-tools jars) is now shipped
- CMake from the IDE: the on-device NDK always uses the legacy toolchain file
