# qt-android-fullport

Qt Creator running natively on Android tablets (arm64, Android 12+) that builds,
deploys and runs Qt 6 Android apps on the device itself.

See [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md) for the design.

## Status

| # | Milestone | State |
|---|---|---|
| 1 | Qt 6.12.0 for Android with on-device tools | ✅ moc, rcc, qmlcachegen, androiddeployqt verified on the emulator |
| 2 | Qt Creator 20.0.2 cross-built for Android | ✅ builds (all selected plugins) |
| — | [Spike 0001](docs/spike-0001-on-device-build.md): build a Qt app *on* Android | ✅ analogclock built, installed and run on-device |
| 3 | Toolchain Set (pinned, relocated Termux packages) | ✅ builds and relocates (90 packages); on-device check pending |
| 4 | Self-contained IDE APK (`io.qtide`) with integrated terminal | 🔧 launches on the emulator: first-run unpack, plugins, toolchain detection ([screenshot](docs/qtide-first-launch.png)) |
| 5 | All samples build on-device and run | todo |
| 6 | Debugging, HTTPS CA bundle, OpenSSL in Qt | todo |

The design follows perox-tools: an integrated terminal and a bundled toolchain, with no
Termux app needed. See [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md).

## Building (on macOS)

    scripts/fetch-sources.sh
    scripts/build-qt-android.sh          # milestone 1
    scripts/build-qtcreator-android.sh   # milestone 2
    scripts/build-toolchain-set.py       # milestone 3

## Testing

`scripts/emulator.sh start|stop` boots the arm64 API 35 tablet AVD (QtIDE_Tablet35).
`scripts/termux-run.sh` and `termux/bootstrap.sh` were used for spike 0001 only; the IDE
itself does not need Termux.

## Known gaps / TODO

- **TLS:** Qt for Android is currently built **without OpenSSL** (`QT_CONFIG(ssl)` off).
  Rebuild Qt with `-openssl-runtime` and OpenSSL 3 headers/libs (e.g. KDAB's
  `android_openssl`), and ship `libssl_3.so`/`libcrypto_3.so` in the IDE APK. Needed for
  HTTPS in Qt Creator (extension manager, downloads). Gradle/JDK TLS is unaffected.
- **Keychain:** credentials are stored in plain text in app-private settings; move to the
  Android Keystore.
