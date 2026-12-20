# Spike 0001: build a Qt app on Android, on Android

**Result: pass (2026-12-20).** `qtbase/examples/widgets/widgets/analogclock` was configured,
compiled, packaged, signed, installed and run entirely on an arm64 Android 15 emulator
(QtIDE_Tablet35). Everything ran on the device; nothing came from the Mac at build time.

![analogclock built on-device](spike-0001-analogclock.png)

## How it ran

The spike used the Termux app as a stand-in for QtIDE's own prefix, with the same Termux
package builds the Toolchain Set ships (see [ARCHITECTURE.md](ARCHITECTURE.md)):

| Step | Tool (on-device) | Notes |
|---|---|---|
| configure | cmake 4.5 + `qt.toolchain.cmake` → shim NDK `android.toolchain.cmake` | `QT_HOST_PATH` = the same Qt (its tools are arm64 Android binaries) |
| moc/rcc/uic | Qt 6.12 tools from milestone 1 | RUNPATH `$ORIGIN/../lib` set with patchelf |
| compile/link | Termux clang 21 + NDK r27 sysroot | merged resource dir (see below) |
| package | androiddeployqt (on-device) → Gradle 9.5.1 + AGP 9 | aapt2 via `android.aapt2FromMavenOverride` |
| sign | zipalign + apksigner (jar) with a keytool-generated debug key | |
| install/run | `pm install`, launcher intent | no crash; screenshot above |

Time: 8 min 38 s wall clock for the first build, almost all of it Gradle downloading AGP and
its dependencies; device CPU time was 39 s.

## Problems found and fixed

1. **NDK toolchain files reject non-desktop hosts.** Patched copies map an Android/aarch64
   host to `linux-aarch64` (`scripts/stage-device-payload.sh`).
2. **`-latomic` / `-l:libunwind.a` not found.** The NDK driver links them from
   `<resource-dir>/lib/linux/aarch64`. The shim's resource dir is Termux clang's own (headers
   and compiler-rt match clang 21) plus the NDK's `lib/linux/aarch64`.
3. **AGP: "Build Tools 37.0.0 is corrupted".** AGP checks that every build-tools binary
   exists (dexdump, split-select, bcc_compat, llvm-rs-cc, lld). Real tools are linked where
   available, failing stubs otherwise; a normal build never runs them.
4. **dpkg conffile prompt / mixed package versions** (Termux-only): irrelevant to the
   Toolchain Set, which ships one consistent snapshot.

## Still to prove

- Running from QtIDE's own prefix (`/data/data/io.qtide/files/usr`, relocated packages)
  inside the app's SELinux domain (`untrusted_app`), not `su`.
- Installing from inside the app (PackageInstaller session / wireless-debugging adb).
- QML examples (qmlcachegen, qmltyperegistrar, QML import scanning on-device).
