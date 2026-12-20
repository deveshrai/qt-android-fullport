# qt-android-fullport

Qt Creator running natively on Android tablets (arm64, Android 12+) that builds,
deploys and runs Qt 6 Android apps on the device itself.

See [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md) for the design.

## Status

| # | Milestone | State |
|---|---|---|
| 1 | Qt 6.12.0 for Android with on-device tools | done (moc, rcc, qmlcachegen, androiddeployqt verified on emulator) |
| 2 | Qt Creator 20.0.2 cross-built for Android | in progress |
| 3 | IDE APK wrapper (sharedUserId=com.termux, targetSdk 28) | todo |
| 4 | Termux bootstrap (toolchain, shim NDK and SDK) | drafted (`termux/bootstrap.sh`) |
| 5 | Deploy and run on the same device (wireless adb) | todo |
| 6 | On-device debugging (lldb) | todo |

## Building (on macOS)

    scripts/fetch-sources.sh
    scripts/build-qt-android.sh

## Device prerequisites

- Termux **from GitHub releases** (signed with the test key; needed for sharedUserId)
- Android 12/13: disable the phantom process killer
  (`adb shell settings put global settings_enable_monitor_phantom_procs false`)

## Known gaps / TODO

- **TLS:** Qt for Android is currently built **without OpenSSL** (`QT_CONFIG(ssl)` off).
  Rebuild Qt with `-openssl-runtime` and OpenSSL 3 headers/libs (e.g. KDAB's
  `android_openssl`), and ship `libssl_3.so`/`libcrypto_3.so` in the IDE APK. Needed for
  HTTPS in Qt Creator (extension manager, downloads). Gradle/JDK TLS is unaffected.
- **Keychain:** credentials are stored in plain text in app-private settings; move to the
  Android Keystore.
