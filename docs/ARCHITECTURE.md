# Quarry: Qt Creator on Android, architecture

Quarry was first called QtIDE; the package name `io.qtide` and some file names still say so.

Goal: Qt Creator runs natively on arm64 Android 12+ tablets and builds, deploys and runs
Qt 6 Android apps on the device. Done means every Qt example for the shipped modules that
supports Android builds on-device and runs.

The design follows [perox-tools](https://github.com/deveshrai/perox-tools) (PeroxIDE).
**The IDE is self-contained:** it has an integrated terminal and a bundled, pinned
toolchain, and needs no other app.

## Decisions

| Topic | Decision | Why |
|---|---|---|
| IDE | Qt Creator 20 compiled with Qt for Android (Widgets); app id `io.qtide` | Real tablet app |
| Terminal | Qt Creator's own Terminal plugin (libptyqt, real PTY). Its shell gets the Toolchain Set environment, like perox-terminal | Integrated; no Termux app |
| Toolchain | **Toolchain Set**: pinned packages (`toolchain-set/set.toml` + `set.lock`, sha256-checked), bundled in the APK, unpacked to `files/usr` on first run. Nothing updates itself (as in perox ADR 0005) | Reproducible; one tested set per release |
| Package source | Termux's package builds (clang 21, lld, cmake, ninja, OpenJDK 17, aapt2, git, bash …), relocated from `/data/data/com.termux/files/usr` to `/data/data/io.qtide/files/usr` | Already ported to bionic; can be replaced one by one with our own builds (~/projects/android-toolchain has clang/lldb/git) |
| Relocation | QtIDE's prefix is *shorter* than Termux's, so every NUL-terminated string containing the old prefix is rewritten in place and padded with NULs (RUNPATH, compiled-in paths); text files are rewritten normally; symlinks are retargeted | No patchelf, no per-package rebuilds |
| Exec | targetSdk 28 (sideload): tools run straight from `files/usr`. Upgrade path to a current targetSdk: perox's `perox_exec.c` (LD_PRELOAD, `linker64` fallback for EACCES) | W^X only applies to targetSdk ≥ 29 |
| Qt for Android | Qt 6.12.0, with its build tools (moc, rcc, qmlcachegen, androiddeployqt, qmlls …) compiled to run *on* Android, so it is its own host Qt | Patches in `patches/qtbase/` |
| NDK | "Shim NDK": the real NDK r27 `build/`, `meta/` and arm64 sysroot; the toolchain bin is clang/lld from the Toolchain Set; the toolchain files are patched to accept an Android host | Google ships no NDK that runs on Android |
| SDK | android-37.0 `android.jar`, build-tools 37.0.0 (d8/apksigner jars + wrappers; aapt2, zipalign, aidl from the Toolchain Set; stubs for tools AGP only checks for) | |
| Gradle | Gradle/AGP run on the on-device JDK 17, with `android.aapt2FromMavenOverride` | Proven in [spike 0001](spike-0001-on-device-build.md) |
| Install and run | PackageInstaller session API from the IDE; `adb` over wireless debugging to `localhost` for logcat and debugging | |
| HTTPS | At startup, join Android's CA certificates into one PEM; set `SSL_CERT_FILE`, `GIT_SSL_CAINFO` and similar (as PeroxIDE does) | |

## On-device layout (`/data/data/io.qtide/`)

```
lib (nativeLibraryDir, from the APK)   Qt libs, libqtcreator, Qt Creator core libs
files/
  qtcreator/                           unpacked IDE tree: lib/qtcreator/plugins, share/qtcreator, libexec/qtcreator
  usr/                                 Toolchain Set (bin, lib, lib/jvm/java-17-openjdk, share …)
  opt/qt/6.12.0/android_arm64_v8a/    Qt for Android, own host tools
  opt/ndk/27.3.13750724/               shim NDK
  opt/sdk/                             android.jar, build-tools, platform-tools (adb), and what the user installs
  opt/licenses/                        licenses.json and texts/, for Help > Licenses (scripts/collect-licenses.py)
  home/                                $HOME: projects, .gradle, .android/debug.keystore
```

## Milestones

1. ✅ Qt 6.12 for Android with on-device tools (`scripts/build-qt-android.sh`).
2. ✅ Qt Creator 20.0.2 cross-built for Android (`scripts/build-qtcreator-android.sh`).
3. Toolchain Set (`scripts/build-toolchain-set.py`). Builds and relocates (90 packages).
4. IDE APK: `io.qtide`, targetSdk 28. It carries the Qt Creator tree, the Toolchain Set, Qt,
   the NDK and the SDK as assets; a first-run unpacker; environment setup for Qt Creator and
   its terminal; a pre-registered Android kit.
5. Build all samples on-device, install them and check each one runs (`docs/SAMPLES.md`).
6. Debugging (lldb-server), the HTTPS CA bundle, the OpenSSL-enabled Qt rebuild.

## Known risks

- APK size: the Toolchain Set is about 1 GB unpacked. Assets are compressed, and the
  first-run unpack takes time and space.
- Memory: Gradle, clangd and compiling on 6–8 GB tablets. Use `-Xmx1536m` and limit `-j`.
- Phantom process killer (Android 12+) can kill long builds: run builds from a foreground
  service, and tell users about the developer-options toggle.
- Multi-user and work profiles: `/data/data` only points at user 0, the same limitation
  Termux has.
