# Quarry

**Qt development on Android, for keyboard and mouse.**

Quarry is Qt Creator 20 and Qt 6.12, running natively on Android. It's made for Android
devices you use like a laptop: tablets with a keyboard cover, Samsung DeX, and
Googlebooks. You write, build, run and debug Qt apps on the device itself, with no PC and
no Termux. The APK installs on any arm64 phone or tablet with Android 12 or later, but the
IDE is designed for a real keyboard, a mouse or touchpad, and a big screen.

![Quarry in Samsung DeX: Calqlatr built in the IDE and running beside it](docs/qtide-tablet-dex-run.png)

![Debugging an app on the same tablet: stopped at a breakpoint, with the stack and locals](docs/quarry-debugger-locals.png)

## What's inside

One sideloaded APK (`io.qtide`) carries everything. On first launch it unpacks about
3 GB into its private storage:

- **Qt Creator 20.0.2**: editor, clangd code model, CMake projects, Qt's examples and
  documentation, an integrated terminal, Git, Android deploy and run.
- **Qt 6.12.0 for Android arm64**, with its build tools (moc, rcc, qmlcachegen,
  androiddeployqt and so on) built to run on Android.
- **A pinned toolchain**: clang/lld 21, CMake, Ninja, JDK 17, Python, lldb, Git, an SSH
  client and bash.
  They are Termux packages relocated into the app, with no Termux app needed. Gradle is
  downloaded by the first build, so that one needs an internet connection.
- **The parts of the Android NDK and SDK** needed to build APKs: sysroot, platform 37,
  build-tools jars and sdkmanager.

Apps you build run on the same device, or on another phone or tablet on the same Wi-Fi,
through Android's **Wireless debugging** (Build → **Devices…**). **Build and Export APK**
saves the app anywhere the file picker reaches, and **Android App Settings** sets its icon,
name, package, version and permissions in CMakeLists.txt or the .pro file. Apps are built
for Android 16 (API 36) and later.

**Open from Git Link** (File menu, or Welcome) clones a repository from GitHub, GitLab or any
Git server and opens the Qt project in it. Projects can live in the device's shared folders,
such as Documents, on an SD card, or in Quarry's own storage.

**Pull Latest Version** (right-click the project) gets the server's new commits and keeps what you
have changed. Where both changed the same lines, you choose what to keep, right in Quarry.

For `git@…` links, make a key in Quarry's terminal with `ssh-keygen -t ed25519`, or copy yours
to `~/.ssh`, and add the `.pub` file's text to your account on the Git server. Without a key such
links are opened over https.

## Status

Version 0.2 is the first full release. Builds in between are numbered `0.2.a0`, `0.2.a1` and so on,
and published as pre-releases. [CHANGELOG.md](CHANGELOG.md) says what changed.

| | |
|---|---|
| ✅ | 245 of Qt's 277 examples build on the device and run (the other 32 can't target Android); see [docs/SAMPLES.md](docs/SAMPLES.md) |
| ✅ | New Project wizard → build → deploy → run, all from the IDE (emulator and a Galaxy Tab on Android 17, in DeX and in tablet mode) |
| ✅ | C++ debugging on the device: breakpoints, stack, locals, continue and stop, from the IDE |
| ✅ | Qt Widgets Designer form editor, including drag and drop from the widget box |
| ✅ | clangd code completion and diagnostics, integrated terminal, Help, app output |
| ✅ | Examples open as a writable copy in `~/projects`, with the full source tree |
| ✅ | QML completion, checks, Follow Symbol and Find References, through Qt's QML language server |
| ✅ | Forms shown in light or dark mode, in the colors of the device, before building |
| ✅ | Devices with 16 KB memory pages (Android 16 emulator) |
| 🔧 | Credentials in the Android Keystore: not done yet |

The full checklist is in [docs/USABILITY.md](docs/USABILITY.md).

## Install

1. Download the newest `QT6.12+QTCreator…apk` from
   [Releases](https://github.com/deveshrai/qt-android-fullport/releases).
2. Install it: `adb install -r <file>.apk`, or open it on the device and allow installs
   from that source. A newer build installs over an older one and keeps your projects.
3. Open **Quarry**. The first launch unpacks the toolchain, which takes a few minutes.
4. To run your apps, open Build → **Devices…** (it also opens by itself when you press
   Run with nothing connected).
   - **This device:** tap *Open Wireless Debugging*, turn it on, tap *Pair device with
     pairing code*, then type the code into Quarry's notification (pull down the shade;
     the code stays on screen) or into the dialog.
   - **Another device on the Wi-Fi:** turn on its Wireless debugging and open *Pair device
     with QR code* to scan the code Quarry shows, or *Pair device with pairing code* and
     type that code next to the device in Quarry's list.
   - **Anything else** (another network, a Chromebook, `adb tcpip`): by address.

   Each device is paired once. Quarry reconnects it whenever it shows up, and the
   device you connect becomes the one Run uses (*Run Here* switches).

Projects live in `~/projects` inside the app. Qt's examples are read-only; opening one
copies it there first.

## Building Quarry (on macOS)

    scripts/fetch-sources.sh
    scripts/build-openssl-android.sh
    scripts/build-qt-android.sh           # Qt for Android, with on-device tools
    scripts/build-qtcreator-android.sh    # Qt Creator cross-built for Android
    scripts/build-toolchain-set.py        # pinned, relocated toolchain
    scripts/stage-device-payload.sh       # NDK/SDK subset
    scripts/collect-sources.py            # where each tool's source is, for its license
    scripts/package-ide-apk.py            # the APK, into dist/

Changes to Qt and Qt Creator are kept as patches in `patches/`. `scripts/qtide-dev-cycle.sh`
packages, installs and launches on a connected device. `scripts/emulator.sh` starts the
arm64 tablet emulator that's used for testing. The design is described in
[docs/ARCHITECTURE.md](docs/ARCHITECTURE.md).

## Known issues

- The IDE's scale on small screens can be set with a number (e.g. `0.8`) in
  `files/.qtide/scale_factor`.
- When an app quits, Application Output can show a `RefBase` warning with a backtrace. It isn't
  a crash: Qt calls `exit()` after `main()` returns and an Android system library logs while it
  is torn down; the app exits normally (code 0).
- Credentials are stored in app-private settings, not yet in the Android Keystore.

## License

| | |
|---|---|
| Quarry, the IDE | [GPL-3.0](LICENSE), like the Qt Creator it's made from |
| The [samples](samples/quarry) | MIT or Apache-2.0: use their code in anything |
| Changes to Qt (`patches/qtbase`) | LGPL-3.0 or GPL, like the files they change |
| Apps you make with Quarry | Yours, under any license. They contain Qt's libraries, so follow the [LGPL](https://doc.qt.io/qt-6/lgpl.html) when you pass them on |

The APK also carries about 200 parts by others, from Clang to fonts. They're listed in
[docs/THIRD-PARTY.md](docs/THIRD-PARTY.md), and in the app under **Help › Licenses…** with their full
texts. [docs/LICENSING.md](docs/LICENSING.md) explains the choices, and `REUSE.toml` covers every file.
The source of the GPL and LGPL programs is attached to each release.

Quarry is an independent project, not made or endorsed by The Qt Company or Google. Qt and Qt Creator
are trademarks of The Qt Company Ltd. Android is a trademark of Google LLC.

Changes are welcome: see [CONTRIBUTING.md](CONTRIBUTING.md).
