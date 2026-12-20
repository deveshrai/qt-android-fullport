# Qt Creator on Android: Architecture

Goal: run Qt Creator natively on arm64 Android 12+ tablets and build, deploy and run
Qt 6 Android apps entirely on the device.

## Decisions

| Topic | Decision | Why |
|---|---|---|
| IDE form | Native APK: Qt Creator compiled with Qt for Android (Widgets) | Real tablet app; keyboard, mouse and touch work |
| Toolchain | Termux packages (clang, lld, cmake, ninja, openjdk-17, gradle, aapt2, zipalign, aidl) | Already ported to Android/bionic and maintained |
| Process access | `android:sharedUserId="com.termux"`, signed with Termux's public GitHub test key | IDE runs as Termux's UID, so it can exec `/data/data/com.termux/files/usr/bin/*` and share `$HOME` |
| targetSdk | 28 | Apps targeting API 29+ can't exec files in app data (W^X). Sideload-only, so this is acceptable |
| ABI | arm64-v8a only | Matches target tablets |

**Requirement for users:** Termux must be the GitHub-release build (test-key signed).
F-Droid and Play builds use different keys, so `sharedUserId` won't match.

## On-device layout

```
/data/data/com.termux/files/
  usr/                         Termux prefix (clang, cmake, ninja, jdk, gradle, aapt2 …)
  home/
    .qtcreator-android/
      qt/6.12.0/android_arm64_v8a/   Qt for Android, with host tools (moc, rcc, uic,
                                     qmlcachegen, androiddeployqt …) built *for arm64 Android*
      ndk/<ver>/                     "Shim NDK": real NDK sysroot/build/cmake/meta copied from
                                     the official NDK, with toolchains/llvm/prebuilt/linux-aarch64/bin
                                     pointing at Termux clang/lld/llvm-* wrappers
      sdk/                           platforms/android-35/android.jar, build-tools/35.0.0
                                     (d8/apksigner jars + wrappers; aapt2/zipalign/aidl -> Termux),
                                     platform-tools (adb -> Termux android-tools)
    projects/                        User workspaces
```

## Components and milestones

1. **Qt for Android with on-device tools.** Cross-build Qt 6.12.0 from macOS with
   `-DQT_FORCE_BUILD_TOOLS=ON`, so moc, rcc and the other tools are built for
   android-arm64 as well as the libraries. Modules: qtbase, qtshadertools,
   qtdeclarative, qtsvg, qttools, qt5compat, qtimageformats.
   Script: `scripts/build-qt-android.sh`.
2. **Qt Creator for Android.** Cross-build Qt Creator 20.0.2 against (1). Patches
   live in `patches/qtcreator/`:
   - Plugin discovery: plugins packaged as `libplugins_*.so` in nativeLibraryDir
     (`extractNativeLibs=true`).
   - Resource paths: `share/qtcreator` unpacked from APK assets on first run.
   - `HostOsInfo` / process environment: present as Linux, with a Termux `PATH`,
     `HOME`, `TMPDIR` and `LD_LIBRARY_PATH`.
   - Android plugin: accept the shim NDK, a linux-aarch64 "host", and an on-device
     adb (`localhost` wireless debugging) or a PackageInstaller fallback.
   - Plugins that are disabled: anything needing QtWebEngine, plus the iOS, QNX,
     MCU, Boot2Qt and Docker plugins.
   - clangd: provided by Termux `clang` (includes clangd).
3. **APK wrapper** (`android-ide/`). Manifest with sharedUserId, targetSdk 28 and
   storage permissions; first-run bootstrap that checks Termux and runs
   `termux/bootstrap.sh`.
4. **Termux bootstrap** (`termux/bootstrap.sh`). `pkg install` the toolchain,
   unpack the Qt SDK, build the shim NDK and SDK, write `gradle.properties` with
   `android.aapt2FromMavenOverride`, and pre-register the kit in Qt Creator
   (via sdktool).
5. **Deploy and run on the same device.** `adb pair`/`adb connect localhost` via
   Wireless debugging (Android 11+) gives full install, run and logcat. The
   fallback is `ACTION_INSTALL_PACKAGE` (install only).
6. **Debugging.** lldb (Termux) plus `lldb-server` pushed into the app.

## Known risks

- Gradle/AGP running on-device: AGP downloads x86-64 aapt2 from Maven, so it must be
  overridden. AGP version must accept JDK 17 (Termux `openjdk-17`/`openjdk-21`).
- Memory: Gradle plus clangd plus compiling on 6–8 GB tablets. Use
  `org.gradle.jvmargs=-Xmx1536m` and limit ninja `-j`.
- Phantom process killer (Android 12+) can kill long builds. Users must disable it:
  `settings put global settings_enable_monitor_phantom_procs false` (Android 14+
  has a developer-options toggle).
- `sharedUserId` is deprecated, but still works for existing and new installs as
  of Android 16.
