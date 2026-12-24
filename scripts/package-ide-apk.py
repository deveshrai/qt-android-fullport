#!/usr/bin/env python3
"""Package QtIDE (io.qtide): Qt Creator for Android plus everything it needs on the device.

    scripts/package-ide-apk.py [--dev] [--skip-gradle]

Writes dist/Quarry-<VERSION>.apk. --dev makes a debuggable one, so that `adb shell run-as
io.qtide` works (scripts/qtide-shell.sh, scripts/uitest.py).

Inputs (built earlier):
  dist/qt/6.12.0/android_arm64_v8a   scripts/build-qt-android.sh
  dist/qtcreator, build/qtc-android  scripts/build-qtcreator-android.sh
  dist/toolchain-set/usr             scripts/build-toolchain-set.py
  dist/payload/{ndk,sdk}             scripts/stage-device-payload.sh

Each component is staged with its on-device paths fixed, packed as assets/qtide/<name>.tar.xz
(no hardlinks; cached by content hash) and listed in assets/qtide/components.txt. Qt Creator's
libraries and plugins go into the APK's native library dir; assets/qtide/plugins.txt lists the
plugins that src/app/qtide_android.cpp links into the unpacked tree.
"""
import argparse, glob, hashlib, json, lzma, os, re, shutil, stat, struct, subprocess, sys, tarfile, zipfile
from concurrent.futures import ProcessPoolExecutor

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
HOME = os.path.expanduser("~")
QT_VER = "6.12.0"
NDK_VER = "27.3.13750724"
API = "android-37.0"
BT = "37.0.0"
CLANG_MAJOR = "21"

DEV_FILES = "/data/data/io.qtide/files"
DEV_USR = DEV_FILES + "/usr"
DEV_QT = f"{DEV_FILES}/opt/qt/{QT_VER}/android_arm64_v8a"
DEV_NDK = f"{DEV_FILES}/opt/ndk/{NDK_VER}"
DEV_SDK = f"{DEV_FILES}/opt/sdk"

MAC_SDK = os.environ.get("ANDROID_SDK_ROOT", f"{HOME}/Library/Android/sdk")
MAC_NDK = f"{MAC_SDK}/ndk/{NDK_VER}"
MAC_QT = f"{ROOT}/dist/qt/{QT_VER}/android_arm64_v8a"
MAC_HOST_QT = f"{HOME}/Qt/{QT_VER}/macos"
JAVA_HOME = os.environ.get("JAVA_HOME", "/Applications/Android Studio.app/Contents/jbr/Contents/Home")

STAGE = f"{ROOT}/build/ide-stage"
APKSRC = f"{ROOT}/build/ide-apk/android-src"
ASSETS = f"{APKSRC}/assets/qtide"
PATCHELF = f"{ROOT}/build/venv/bin/patchelf"


def log(*a):
    print("[package]", *a, flush=True)


def is_elf(p):
    try:
        with open(p, "rb") as f:
            return f.read(4) == b"\x7fELF"
    except OSError:
        return False


def is_text(p):
    with open(p, "rb") as f:
        return b"\0" not in f.read(8192)


def write(p, text, mode=0o644):
    os.makedirs(os.path.dirname(p), exist_ok=True)
    if os.path.lexists(p):
        os.remove(p)
    with open(p, "w") as f:
        f.write(text)
    os.chmod(p, mode)


def version():
    """VERSION ("0.2", then "0.2.a0" ... "0.2.a9", "0.2.aa" ... "0.2.az", "0.2.b0" ...) and the
    number Android compares to tell an update from a downgrade."""
    with open(f"{ROOT}/VERSION") as f:
        name = f.read().strip()
    major, minor, *build = name.split(".")
    n = 0
    if build:
        digits = "0123456789abcdefghijklmnopqrstuvwxyz"
        n = 1 + (ord(build[0][0]) - ord("a")) * 36 + digits.index(build[0][1])
    return name, int(major) * 1000000 + int(minor) * 10000 + n


def link(target, p):
    os.makedirs(os.path.dirname(p), exist_ok=True)
    if os.path.lexists(p):
        os.remove(p)
    os.symlink(target, p)


def rewrite_text_tree(root, pairs):
    for dirpath, _, files in os.walk(root):
        for n in files:
            p = os.path.join(dirpath, n)
            if os.path.islink(p) or not os.path.isfile(p) or not is_text(p):
                continue
            with open(p, "rb") as f:
                s = f.read()
            t = s
            for old, new in pairs:
                t = t.replace(old.encode(), new.encode())
            if t != s:
                mode = os.stat(p).st_mode
                os.chmod(p, mode | stat.S_IWUSR)
                with open(p, "wb") as f:
                    f.write(t)
                os.chmod(p, mode)


# ---- components ---------------------------------------------------------------------------

# What every Android has for programs outside an app (/system/lib64, public for the linker).
SYSTEM_LIBS = {"libc.so", "libm.so", "libdl.so", "liblog.so", "libz.so", "libandroid.so", "libEGL.so", "libGLESv2.so",
               "libstdc++.so", "libOpenSLES.so", "libmediandk.so", "libjnigraphics.so", "libvulkan.so", "ld-android.so"}


def needed(path):
    """The libraries an arm64 ELF file asks for, or None for another kind of file."""
    with open(path, "rb") as f:
        d = f.read()
    if len(d) < 64 or d[:5] != b"\x7fELF\x02" or struct.unpack_from("<HH", d, 16)[0] not in (2, 3):
        return None
    (off,), (size, count) = struct.unpack_from("<Q", d, 32), struct.unpack_from("<HH", d, 54)
    seg = [struct.unpack_from("<IIQQQQQQ", d, off + i * size) for i in range(count)]
    at = lambda v: next(s[2] + v - s[3] for s in seg if s[0] == 1 and s[3] <= v < s[3] + s[5])
    dyn = next((s for s in seg if s[0] == 2), None)
    if not dyn:
        return []
    tags = [struct.unpack_from("<qQ", d, p) for p in range(dyn[2], dyn[2] + dyn[5], 16)]
    names = at(next(v for t, v in tags if t == 5))
    return [d[names + v:d.index(b"\0", names + v)].decode() for t, v in tags if t == 1]


def check_libraries(usr):
    """Every program must find its libraries: beside it, in lib/, or in Android itself."""
    have = {n for _, _, fs in os.walk(usr) for n in fs} | SYSTEM_LIBS
    missing = {}
    for dirpath, _, filenames in os.walk(usr):
        for n in filenames:
            p = os.path.join(dirpath, n)
            if not os.path.islink(p) and os.path.isfile(p) and n != "libjsound.so":  # Java's sound: not shipped, not used
                for lib in needed(p) or []:
                    if lib not in have:
                        missing.setdefault(lib, []).append(os.path.relpath(p, usr))
    if missing:
        sys.exit("libraries missing from the toolchain: " + "; ".join(f"{k} (for {', '.join(v[:4])})" for k, v in missing.items()))


def stage_toolchain(dst):
    shutil.copytree(f"{ROOT}/dist/toolchain-set/usr", f"{dst}/usr", symlinks=True)
    os.makedirs(f"{dst}/usr/tmp", exist_ok=True)
    # SSH: the client only, for Git. Without its server, Kerberos' servers and tools, and what
    # belongs to the Termux app.
    for pattern in ("bin/sshd bin/ssha bin/scpa bin/sftpa bin/drill bin/ldns-config bin/compile_et "
                    "bin/gss-* bin/k5srvutil bin/kadmin* bin/kdb5_util bin/kdestroy bin/kinit bin/klist bin/kpasswd "
                    "bin/kprop* bin/krb5* bin/ksu bin/kswitch bin/ktutil bin/kvno bin/sclient bin/sim_* bin/sserver "
                    "bin/uuclient bin/uuserver etc/ssh/moduli etc/ssh/sshd_config* libexec/sshd-* "
                    "libexec/ssh-keysign libexec/ssh-sk-helper libexec/ssh-pkcs11-helper libexec/*ssh-agent.sh "
                    "lib/krb5 lib/libgssrpc* lib/libkadm5* lib/libkdb5* lib/libkrad* lib/libverto* "
                    "lib/cmake/resolv_wrapper share/et share/examples/krb5 var/krb5kdc "
                    "var/service var/run/README.openssh").split():
        for p in glob.glob(f"{dst}/usr/{pattern}"):
            shutil.rmtree(p) if os.path.isdir(p) and not os.path.islink(p) else os.remove(p)
    shutil.copy(f"{ROOT}/assets/ssh/ssh_known_hosts", f"{dst}/usr/etc/ssh/ssh_known_hosts")
    check_libraries(f"{dst}/usr")
    os.makedirs(f"{dst}/usr/etc/ssh/ssh_config.d", exist_ok=True)
    shutil.copy(f"{ROOT}/assets/ssh/quarry.conf", f"{dst}/usr/etc/ssh/ssh_config.d/quarry.conf")
    # The license texts the packages' share/doc/*/copyright link to (package termux-licenses).
    os.makedirs(f"{dst}/usr/share/LICENSES")
    git = ["git", "-C", f"{ROOT}/build/termux-packages"]
    for path in subprocess.run([*git, "ls-tree", "-r", "--name-only", "origin/HEAD", "packages/termux-licenses/LICENSES/"],
                               capture_output=True, text=True, check=True).stdout.splitlines():
        with open(f"{dst}/usr/share/LICENSES/{os.path.basename(path)}", "wb") as f:
            f.write(subprocess.run([*git, "show", f"origin/HEAD:{path}"], capture_output=True, check=True).stdout)
    # What Termux's openjdk-17 postinst does (update-alternatives): put the JDK tools on PATH.
    jbin = f"{dst}/usr/lib/jvm/java-17-openjdk/bin"
    for t in sorted(os.listdir(jbin)):
        if not os.path.lexists(f"{dst}/usr/bin/{t}"):
            os.symlink(f"../lib/jvm/java-17-openjdk/bin/{t}", f"{dst}/usr/bin/{t}")


def stage_qt(dst):
    q = f"{dst}/opt/qt/{QT_VER}/android_arm64_v8a"
    shutil.copytree(MAC_QT, q, symlinks=True, ignore=shutil.ignore_patterns("sbom"))
    # This Qt's tools run on the device, so it is its own host Qt.
    conf = f"{q}/bin/target_qt.conf"
    with open(conf) as f:
        s = f.read()
    s = re.sub(r"(?m)^HostPrefix=.*$", "HostPrefix=..", s)
    s = re.sub(r"(?m)^HostData=.*$", "HostData=.", s)
    s = re.sub(r"(?m)^HostBinaries=.*$", "HostBinaries=bin", s)
    s = re.sub(r"(?m)^HostLibraryExecutables=.*$", "HostLibraryExecutables=libexec", s)
    write(conf, s)
    # qmake6 is a hardlink to qmake on the build host; components carry no hardlinks, and two
    # separate copies make Qt Creator register the same Qt twice (sdktool + PATH detection).
    if os.path.exists(f"{q}/bin/qmake6"):
        os.remove(f"{q}/bin/qmake6")
        os.symlink("qmake", f"{q}/bin/qmake6")
    rewrite_text_tree(q, [(MAC_QT, DEV_QT), (MAC_HOST_QT, DEV_QT), (MAC_NDK, DEV_NDK), (MAC_SDK, DEV_SDK)])
    # qmake's android-clang spec finds clang under prebuilt/$$NDK_HOST: on the device that's the
    # NDK's Android-hosted toolchain, not the build machine's.
    qdev = f"{q}/mkspecs/qdevice.pri"
    with open(qdev) as f:
        s = f.read()
    write(qdev, re.sub(r"(?m)^DEFAULT_ANDROID_NDK_HOST = .*$", "DEFAULT_ANDROID_NDK_HOST = linux-aarch64", s))
    shutil.copy2(f"{MAC_NDK}/toolchains/llvm/prebuilt/darwin-x86_64/sysroot/usr/lib/aarch64-linux-android/libc++_shared.so",
                 f"{q}/lib/libc++_shared.so")
    # OpenSSL that Qt's CMake bundles into apps (OPENSSL_ROOT_DIR, set by QtIDE).
    shutil.copytree(f"{ROOT}/dist/openssl/lib", f"{q}/openssl")
    # Symbol fonts every app gets (the Android template's assets; patch 0014 loads them).
    fonts = f"{q}/src/android/templates/assets/fonts"
    os.makedirs(fonts, exist_ok=True)
    for name in ("NotoSansSymbols2-Regular.ttf", "NotoSansMath-Regular.ttf", "OFL-NotoSansSymbols2.txt", "OFL-NotoSansMath.txt"):
        shutil.copy2(f"{ROOT}/assets/fonts/{name}", f"{fonts}/{name}")
    for sub in ("doc", "examples"):   # the "docs" component
        shutil.rmtree(f"{q}/{sub}", ignore_errors=True)
        os.symlink(f"../../../qt-docs/{sub}", f"{q}/{sub}")
    # cmake --install leaves Qt's ELF files with symbols: strip them (this also keeps the apps
    # QtIDE builds small, since they bundle these libraries).
    strip = f"{MAC_NDK}/toolchains/llvm/prebuilt/darwin-x86_64/bin/llvm-strip"
    elfs = []
    for dirpath, _, files in os.walk(q):
        for n in files:
            p = os.path.join(dirpath, n)
            if not os.path.islink(p) and (n.endswith(".so") or "/bin/" in p or "/libexec/" in p) and is_elf(p):
                elfs.append(p)
    for i in range(0, len(elfs), 200):
        subprocess.run([strip, "--strip-unneeded", *elfs[i:i + 200]], check=True)
    # On Android, QFactoryLoader looks for libplugins_<type>_*.so directly in the plugin root (the
    # flat APK layout). Link them there so Qt tools that run on the device (svgtoqml needs the
    # "minimal" QPA plugin) find their plugins.
    for dirpath, _, files in os.walk(f"{q}/plugins"):
        if dirpath == f"{q}/plugins":
            continue
        for n in files:
            if n.startswith("libplugins_") and n.endswith(".so") and not os.path.lexists(f"{q}/plugins/{n}"):
                os.symlink(os.path.relpath(f"{dirpath}/{n}", f"{q}/plugins"), f"{q}/plugins/{n}")
    # Qt's libraries find each other (RUNPATH is not inherited from the executable on bionic).
    for n in os.listdir(f"{q}/lib"):
        p = f"{q}/lib/{n}"
        if n.endswith(".so") and not os.path.islink(p) and is_elf(p):
            subprocess.run([PATCHELF, "--set-rpath", "$ORIGIN", p], check=True)
    for sub in ("bin", "libexec"):
        for n in os.listdir(f"{q}/{sub}"):
            p = f"{q}/{sub}/{n}"
            if not os.path.islink(p) and is_elf(p):
                subprocess.run([PATCHELF, "--set-rpath", "$ORIGIN/../lib", p], check=True)


def stage_ndk(dst):
    n = f"{dst}/opt/ndk/{NDK_VER}"
    src = f"{ROOT}/dist/payload/ndk"
    os.makedirs(n)
    for item in ("source.properties", "meta", "build"):
        s = f"{src}/{item}"
        (shutil.copytree if os.path.isdir(s) else shutil.copy2)(s, f"{n}/{item}")
    tc = f"{n}/toolchains/llvm/prebuilt/linux-aarch64"
    shutil.copytree(f"{src}/sysroot", f"{tc}/sysroot", symlinks=True)
    for t in ("ld.lld", "lld", "llvm-ar", "llvm-ranlib", "llvm-strip", "llvm-objcopy", "llvm-objdump",
              "llvm-nm", "llvm-readelf", "llvm-readobj", "llvm-strings", "llvm-symbolizer", "llvm-as",
              "llvm-dwarfdump", "clang-tidy", "clangd", "clang-format", "lldb", "lldb-server"):
        if os.path.lexists(f"{ROOT}/dist/toolchain-set/usr/bin/{t}"):
            link(f"{DEV_USR}/bin/{t}", f"{tc}/bin/{t}")
    link(f"{DEV_USR}/bin/ld.lld", f"{tc}/bin/ld")
    # Resource dir: Termux clang's own + the NDK's lib/linux/aarch64 (libunwind, libatomic).
    tres_mac = f"{ROOT}/dist/toolchain-set/usr/lib/clang/{CLANG_MAJOR}"
    tres_dev = f"{DEV_USR}/lib/clang/{CLANG_MAJOR}"
    res = f"{tc}/lib/clang/{CLANG_MAJOR}"
    for d in ("include", "bin", "share"):
        if os.path.exists(f"{tres_mac}/{d}"):
            link(f"{tres_dev}/{d}", f"{res}/{d}")
    for f in os.listdir(f"{tres_mac}/lib/linux"):
        link(f"{tres_dev}/lib/linux/{f}", f"{res}/lib/linux/{f}")
    shutil.copytree(f"{src}/clang-runtime/aarch64", f"{res}/lib/linux/aarch64")
    dev_res = f"{DEV_NDK}/toolchains/llvm/prebuilt/linux-aarch64/lib/clang/{CLANG_MAJOR}"
    dev_sysroot = f"{DEV_NDK}/toolchains/llvm/prebuilt/linux-aarch64/sysroot"
    for cc in ("clang", "clang++"):
        write(f"{tc}/bin/{cc}",
              f'#!{DEV_USR}/bin/sh\nexec "{DEV_USR}/bin/{cc}" --sysroot="{dev_sysroot}" '
              f'-resource-dir="{dev_res}" "$@"\n', 0o755)


def stage_sdk(dst):
    s = f"{dst}/opt/sdk"
    src = f"{ROOT}/dist/payload/sdk"
    shutil.copytree(f"{src}/platforms", f"{s}/platforms", symlinks=True)
    # Not Google's licenses/ folder: its files record that someone accepted the SDK license, and
    # that is for each user to do when Quarry's SDK manager or Gradle downloads something.
    write(f"{s}/.quarry", "Installed by Quarry. Packages added here with the SDK manager survive updates.\n")
    b = f"{s}/build-tools/{BT}"
    shutil.copytree(f"{src}/build-tools/lib", f"{b}/lib")
    for f in ("source.properties", "package.xml", "core-lambda-stubs.jar"):
        if os.path.exists(f"{src}/build-tools/{f}"):
            shutil.copy2(f"{src}/build-tools/{f}", f"{b}/{f}")
    usrbin = f"{ROOT}/dist/toolchain-set/usr/bin"
    for t in ("aapt", "aapt2", "zipalign", "aidl", "dexdump", "split-select", "lld"):
        if os.path.lexists(f"{usrbin}/{t}"):
            link(f"{DEV_USR}/bin/{t}", f"{b}/{t}")
        else:  # AGP only checks these exist
            write(f"{b}/{t}", f'#!{DEV_USR}/bin/sh\necho "{t} is not available on this device" >&2\nexit 1\n', 0o755)
    for t in ("bcc_compat", "llvm-rs-cc"):
        write(f"{b}/{t}", f'#!{DEV_USR}/bin/sh\necho "{t} is not available on this device" >&2\nexit 1\n', 0o755)
    os.makedirs(f"{b}/renderscript", exist_ok=True)
    for j, main in (("d8", "com.android.tools.r8.D8"), ("apksigner", "com.android.apksigner.ApkSignerTool")):
        write(f"{b}/{j}", f'#!{DEV_USR}/bin/sh\nexec "{DEV_USR}/bin/java" -Xmx1g -cp "{DEV_SDK}/build-tools/{BT}/lib/{j}.jar" {main} "$@"\n', 0o755)
    # sdkmanager (pure Java): Qt Creator lists installed SDK platforms/build-tools with it.
    ct_src = f"{MAC_SDK}/cmdline-tools/latest"
    ct = f"{s}/cmdline-tools/latest"
    os.makedirs(f"{ct}/bin")
    shutil.copy2(f"{ct_src}/source.properties", ct)
    with zipfile.ZipFile(f"{ct_src}/lib/sdkmanager-classpath.jar") as z:
        mf = z.read("META-INF/MANIFEST.MF").decode().replace("\r", "").replace("\n ", "")
    jars = re.search(r"^Class-Path: (.*)$", mf, re.M).group(1).split()
    for j in ["sdkmanager-classpath.jar"] + jars:
        os.makedirs(os.path.dirname(f"{ct}/lib/{j}"), exist_ok=True)
        shutil.copy2(f"{ct_src}/lib/{j}", f"{ct}/lib/{j}")
    with open(f"{ct_src}/bin/sdkmanager") as f:
        script = f.read()
    write(f"{ct}/bin/sdkmanager", script.replace("#!/usr/bin/env sh", f"#!{DEV_USR}/bin/sh", 1), 0o755)
    link(f"{DEV_USR}/bin/adb", f"{s}/platform-tools/adb")
    write(f"{s}/platform-tools/source.properties", "Pkg.Revision=37.0.0\nPkg.Path=platform-tools\n")


def stage_qtcreator(dst):
    q = f"{dst}/qtcreator"
    src = f"{ROOT}/dist/qtcreator"
    shutil.copytree(f"{src}/share", f"{q}/share", symlinks=True)
    # Lua plugins that download glibc language servers (unusable on Android) or are demos/tests;
    # luals/rustls would also need the LuaLanguageClient plugin and show load errors.
    for lp in ("luals", "rustls", "luatests", "tellajoke"):
        shutil.rmtree(f"{q}/share/qtcreator/lua-plugins/{lp}", ignore_errors=True)
    shutil.copytree(f"{src}/libexec", f"{q}/libexec", symlinks=True)
    # Tools > External: a QML viewer without a window to show it in, and vi, which isn't here.
    for tool in ("qml", "qmlscene", "vi"):
        os.remove(f"{q}/share/qtcreator/externaltools/{tool}.xml")
    shutil.copy2(f"{ROOT}/CHANGELOG.md", f"{q}/share/qtcreator/changelog/quarry.md")
    os.makedirs(f"{q}/bin", exist_ok=True)           # applicationDirPath() on Android
    os.makedirs(f"{q}/lib/qtcreator/plugins", exist_ok=True)  # links made at runtime
    # Install settings: defaults for the user settings (Android SDK/NDK/JDK locations).
    # [Settings] InstallSettings points at itself: the IDE counts as "linked with Qt" (no prompt).
    write(f"{q}/share/qtcreator/QtProject/QtCreator.ini", f"""[AndroidConfigurations]
SDKLocation={DEV_SDK}
DefaultNdkLocation={DEV_NDK}
CustomNdkLocations={DEV_NDK}
OpenJDKLocation={DEV_USR}/lib/jvm/java-17-openjdk
AllEssentialsInstalled=true
AutomatiKitCreation=true

[Terminal]
ShellPath={DEV_USR}/bin/bash
FontFamily=Source Code Pro

[Settings]
InstallSettings={DEV_FILES}/qtcreator/share/qtcreator

[Directories]
Projects={DEV_FILES}/home/projects
UseProjectsDirectory=true

[ProjectExplorer]
Settings\\AutoRestoreLastSession=true
""")
    # Register the Qt version (the Android plugin then creates the kit).
    sdktool = f"{HOME}/Qt/Tools/sdktool/libexec/sdktool"
    if not os.path.exists(sdktool):
        sdktool = shutil.which("sdktool") or sdktool
    subprocess.run([sdktool, f"--sdkpath={q}/share/qtcreator/QtProject/qtcreator", "addQt",
                    "--id", "qtide.qt6.android", "--name", f"Qt {QT_VER} for Android (Quarry)",
                    "--qmake", f"{DEV_QT}/bin/qmake", "--type", "Qt4ProjectManager.QtVersion.Android",
                    "--abis", "arm64-v8a"], check=True)


# Qt documentation (Help) and the examples Welcome -> Examples lists: only examples whose Qt
# components this Qt ships. Kept out of the "qt" component (Qt's doc/ and examples/ link here)
# so a Qt update doesn't re-unpack them.
MAC_DOCS = f"{HOME}/Qt/Docs/Qt-{QT_VER}"
MAC_EXAMPLES = f"{HOME}/Qt/Examples/Qt-{QT_VER}"
QCH = ("qtcore qtgui qtwidgets qtnetwork qtsql qtxml qtconcurrent qtopengl qtprintsupport qttestlib "
       "qtqml qtqmlcore qtqmlmodels qtqmlnetwork qtqmltest qtqmlxmllistmodel qtqmlworkerscript qtquick "
       "qtquickcontrols qtquickdialogs qtquickeffects qtlabsplatform qtsvg qtlinguist qtuitools qthelp "
       "qtcore5compat qtimageformats qtshadertools qttasktree qtdoc qtcmake qmake qtandroid").split()


def example_supported(proj_dir):
    have = {n[3:] for n in os.listdir(f"{MAC_QT}/lib/cmake") if n.startswith("Qt6")}
    try:
        cm = open(f"{proj_dir}/CMakeLists.txt").read()
    except OSError:
        return False
    for m in re.finditer(r"find_package\(\s*Qt6?\b([^)]*)\)", cm, re.S):
        body = m.group(1)
        if "OPTIONAL_COMPONENTS" in body:
            body = body.split("OPTIONAL_COMPONENTS")[0]
        comps = re.findall(r"\b([A-Z][A-Za-z0-9]+)\b", body.replace("REQUIRED", "").replace("COMPONENTS", ""))
        if any(c not in have for c in comps):
            return False
    return True


def stage_fonts(dst):
    # Fonts for Quarry (editor choices, and symbol fallbacks Android's fonts lack), with licences.
    shutil.copytree(f"{ROOT}/assets/fonts", f"{dst}/opt/fonts")


def stage_licenses(dst):
    # Help > Licenses: what everything in the APK is, and its license texts.
    subprocess.run([sys.executable, f"{ROOT}/scripts/collect-licenses.py"], check=True)
    shutil.copytree(f"{ROOT}/build/licenses", f"{dst}/opt/licenses")


def stage_samples(dst):
    # Quarry's own samples (ports of PeroxIDE's), copied to ~/projects on first start. Each gets
    # a version (a hash of its files): Quarry replaces an unchanged copy when it changes.
    out = f"{dst}/opt/quarry-samples"
    shutil.copytree(f"{ROOT}/samples/quarry", out,
                    ignore=shutil.ignore_patterns("build", "*.user", ".qtcreator", ".DS_Store"))
    for name in sorted(os.listdir(out)):
        d = f"{out}/{name}"
        if not os.path.isdir(d):
            continue
        h = hashlib.sha1()
        for dirpath, dirnames, filenames in os.walk(d):
            dirnames.sort()
            for f in sorted(filenames):
                p = os.path.join(dirpath, f)
                h.update(os.path.relpath(p, d).encode() + b"\0")
                with open(p, "rb") as fh:
                    h.update(fh.read())
        write(f"{d}/.quarry-version", h.hexdigest()[:16] + "\n")


def stage_docs(dst):
    d = f"{dst}/opt/qt-docs"
    os.makedirs(f"{d}/doc"); os.makedirs(f"{d}/examples")
    for q in QCH:
        if os.path.exists(f"{MAC_DOCS}/{q}.qch"):
            shutil.copy2(f"{MAC_DOCS}/{q}.qch", f"{d}/doc/{q}.qch")
    kept = 0
    for mod in sorted(os.listdir(MAC_DOCS)):
        for kind in ("examples", "demos"):
            man = f"{MAC_DOCS}/{mod}/{kind}-manifest.xml"
            if not os.path.exists(man):
                continue
            xml = open(man, encoding="utf-8").read()
            out = []
            for ex in re.findall(r"\s*<example .*?</example>", xml, re.S):
                pp = re.search(r'projectPath="([^"]+)"', ex)
                if not pp:
                    continue
                proj = os.path.dirname(pp.group(1))
                if not example_supported(f"{MAC_EXAMPLES}/{proj}"):
                    continue
                if not os.path.exists(f"{d}/examples/{proj}"):
                    shutil.copytree(f"{MAC_EXAMPLES}/{proj}", f"{d}/examples/{proj}", symlinks=True)
                out.append(ex)
            if not out:
                continue
            kept += len(out)
            head = xml[:xml.index("<example ")].rstrip()
            tail = xml[xml.rindex("</example>") + len("</example>"):]
            write(f"{d}/doc/{mod}/{kind}-manifest.xml", head + "".join(out) + tail)
    log("  examples listed:", kept)


COMPONENTS = [  # name, root (relative to files/), stage function
    ("toolchain", "usr", stage_toolchain),
    ("qt", "opt/qt", stage_qt),
    ("ndk", "opt/ndk", stage_ndk),
    ("sdk", "opt/sdk", stage_sdk),
    ("qtcreator", "qtcreator", stage_qtcreator),
    ("docs", "opt/qt-docs", stage_docs),
    ("samples", "opt/quarry-samples", stage_samples),
    ("fonts", "opt/fonts", stage_fonts),
    ("licenses", "opt/licenses", stage_licenses),
]


def tree_hash(root):
    h = hashlib.sha256()
    for dirpath, dirnames, files in os.walk(root):
        dirnames.sort()
        for n in sorted(files + [d for d in dirnames if os.path.islink(os.path.join(dirpath, d))]):
            p = os.path.join(dirpath, n)
            st = os.lstat(p)
            h.update(os.path.relpath(p, root).encode())
            h.update(str((st.st_mode, st.st_size)).encode())
            if os.path.islink(p):
                h.update(os.readlink(p).encode())
            elif stat.S_ISREG(st.st_mode) and st.st_size < 4 << 20:
                with open(p, "rb") as f:
                    h.update(f.read())
            else:
                h.update(str(st.st_mtime_ns).encode())
    return h.hexdigest()[:16]


def pack(args):
    name, src, out = args
    tmp = out + ".part"
    with tarfile.open(tmp, "w:xz", preset=6, format=tarfile.PAX_FORMAT) as tar:
        for entry in sorted(os.listdir(src)):
            for dirpath, dirnames, files in os.walk(os.path.join(src, entry)):
                dirnames.sort()
                for n in [""] + sorted(files) + [d for d in dirnames if os.path.islink(os.path.join(dirpath, d))]:
                    p = os.path.join(dirpath, n) if n else dirpath
                    tar.inodes = {}  # never store hardlinks
                    tar.add(p, arcname=os.path.relpath(p, src), recursive=False)
    os.replace(tmp, out)
    return name


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--dev", action="store_true", help="debuggable, for run-as and the test scripts")
    ap.add_argument("--skip-gradle", action="store_true", help="only stage and pack assets")
    args = ap.parse_args()

    os.makedirs(ASSETS, exist_ok=True)
    lines, jobs = [], []
    for name, root, fn in COMPONENTS:
        d = f"{STAGE}/{name}"
        shutil.rmtree(d, ignore_errors=True)
        log("staging", name)
        fn(d)
        ver = tree_hash(d)
        lines.append(f"{name} {ver} {root}")
        out = f"{ASSETS}/{name}.tar.xz"
        stamp = f"{ASSETS}/.{name}.version"
        if os.path.exists(out) and os.path.exists(stamp) and open(stamp).read() == ver:
            log("  unchanged", ver)
            continue
        jobs.append((name, d, out))
        with open(stamp + ".pending", "w") as f:
            f.write(ver)
    if jobs:
        log("packing", ", ".join(j[0] for j in jobs))
        with ProcessPoolExecutor(max_workers=len(jobs)) as ex:
            for name in ex.map(pack, jobs):
                os.replace(f"{ASSETS}/.{name}.version.pending", f"{ASSETS}/.{name}.version")
                log("  packed", name, f"{os.path.getsize(f'{ASSETS}/{name}.tar.xz') >> 20} MiB")
    write(f"{ASSETS}/components.txt", "# name version root\n" + "\n".join(lines) + "\n")

    plugins = sorted(n for n in os.listdir(f"{ROOT}/dist/qtcreator/lib/qtcreator/plugins") if n.endswith(".so"))
    write(f"{ASSETS}/plugins.txt", "\n".join(plugins) + "\n")

    for f in ("AndroidManifest.xml", "build.gradle"):
        shutil.copy2(f"{ROOT}/android-ide/{f}", f"{APKSRC}/{f}")
    for d in ("res", "src"):  # resources, and Quarry's own Java (io.qtide.*)
        if os.path.isdir(f"{ROOT}/android-ide/{d}"):
            shutil.copytree(f"{ROOT}/android-ide/{d}", f"{APKSRC}/{d}", dirs_exist_ok=True)
    if args.dev:
        p = f"{APKSRC}/build.gradle"
        with open(p) as f:
            s = f.read()
        assert s.count("debuggable false") == 1
        write(p, s.replace("debuggable false", "debuggable true"))
    if args.skip_gradle:
        return

    # androiddeployqt: Qt Creator's generated settings, plus our package and all plugins.
    settings_in = f"{ROOT}/build/qtc-android/src/app/android-qtcreator-deployment-settings.json"
    with open(settings_in) as f:
        s = json.load(f)
    libdir = f"{ROOT}/dist/qtcreator/lib/qtcreator"
    extra = [f"{libdir}/plugins/{p}" for p in plugins]
    extra += [f"{libdir}/{n}" for n in sorted(os.listdir(libdir)) if n.endswith(".so")]
    # androiddeployqt does not follow the Qt dependencies of extra libs; add them ourselves.
    readelf = f"{MAC_NDK}/toolchains/llvm/prebuilt/darwin-x86_64/bin/llvm-readelf"
    qtlib = f"{MAC_QT}/lib"
    seen, todo = set(), list(extra)
    while todo:
        lib = todo.pop()
        out = subprocess.run([readelf, "-d", lib], capture_output=True, text=True).stdout
        for needed in re.findall(r"\(NEEDED\)\s+Shared library: \[([^\]]+)\]", out):
            if needed.startswith("libQt6") and needed not in seen and os.path.exists(f"{qtlib}/{needed}"):
                seen.add(needed)
                todo.append(f"{qtlib}/{needed}")
    extra += [f"{qtlib}/{n}" for n in sorted(seen)]
    extra += [f"{ROOT}/dist/openssl/lib/libcrypto_3.so", f"{ROOT}/dist/openssl/lib/libssl_3.so"]  # IDE's own TLS
    s["android-extra-libs"] = ",".join(extra)
    # Qt plugins Qt Creator loads at runtime but androiddeployqt cannot infer.
    for plug in ("sqldrivers/libplugins_sqldrivers_qsqlite_arm64-v8a.so",
                 "tls/libplugins_tls_qopensslbackend_arm64-v8a.so"):
        path = f"{MAC_QT}/plugins/{plug}"
        if path not in s["android-deploy-plugins"]:
            s["android-deploy-plugins"] += ";" + path
    s["android-package-source-directory"] = APKSRC
    s["android-package-name"] = "io.qtide"
    s["android-app-name"] = "Quarry"
    s["android-min-sdk-version"] = "28"
    s["android-target-sdk-version"] = "28"
    s["android-version-name"], code = version()
    s["android-version-code"] = str(code)
    s["android-legacy-packaging"] = True
    s["extraLibraryDirs"] = [libdir, f"{libdir}/plugins"]
    settings = f"{ROOT}/build/ide-apk/deployment-settings.json"
    with open(settings, "w") as f:
        json.dump(s, f, indent=1)

    out = f"{ROOT}/build/ide-apk/android-build"
    # androiddeployqt expects the application library in the output's libs/ (CMake puts it there).
    os.makedirs(f"{out}/libs/arm64-v8a", exist_ok=True)
    shutil.copy2(f"{ROOT}/build/qtc-android/src/app/libqtcreator_arm64-v8a.so",
                 f"{out}/libs/arm64-v8a/libqtcreator_arm64-v8a.so")
    env = dict(os.environ, JAVA_HOME=JAVA_HOME)
    log("androiddeployqt")
    subprocess.run([f"{MAC_HOST_QT}/bin/androiddeployqt", "--input", settings, "--output", out,
                    "--release", "--gradle"], check=True, env=env)
    # Qt's Java loader dlopens every bundled lib at startup; Qt Creator plugins must instead be
    # loaded by its PluginManager (through the links in the unpacked tree), so drop them here.
    # Also: every Qt module goes in qt_libs (loaded first, before Qt's Java side starts the app),
    # and both lists are in dependency order.
    libsxml = f"{out}/res/values/libs.xml"
    with open(libsxml) as f:
        x = f.read()
    libdir_apk = f"{out}/libs/arm64-v8a"
    deps = {}
    for n in os.listdir(libdir_apk):
        if n.endswith(".so"):
            o = subprocess.run([readelf, "-d", f"{libdir_apk}/{n}"], capture_output=True, text=True).stdout
            deps[n[3:-3]] = [d[3:-3] for d in re.findall(r"\(NEEDED\)\s+Shared library: \[([^\]]+)\]", o)]

    def array(name):
        m = re.search(rf'(<array name="{name}">)(.*?)(\s*</array>)', x, re.S)
        return m, re.findall(r"<item>arm64-v8a;([^<]+)</item>", m.group(2))

    def topo(names):
        order, seen = [], set()
        def visit(n):
            if n in seen:
                return
            seen.add(n)
            for d in deps.get(n, []):
                if d in names:
                    visit(d)
            order.append(n)
        for n in names:
            visit(n)
        return order

    plugin_names = {p[3:-3] for p in plugins}
    _, qt_libs = array("qt_libs")
    _, bundled = array("bundled_libs")
    qt_set = [n for n in dict.fromkeys(qt_libs + [b for b in bundled if b.startswith("Qt6")])
              if n.startswith("Qt6") or n == "c++_shared"]
    other = [n for n in dict.fromkeys(qt_libs + bundled)
             if not (n.startswith("Qt6") or n == "c++_shared") and n not in plugin_names]
    new_qt = ["c++_shared"] + [n for n in topo(qt_set) if n != "c++_shared"]
    new_bundled = topo(other)
    for name, items in (("qt_libs", new_qt), ("bundled_libs", new_bundled)):
        m, _ = array(name)
        body = "".join(f"\n        <item>arm64-v8a;{n}</item>" for n in items)
        x = x[:m.start()] + m.group(1) + body + m.group(3) + x[m.end():]
    with open(libsxml, "w") as f:
        f.write(x)
    # Java parts of the Qt modules androiddeployqt did not see (e.g. Qt6AndroidQuick.jar, whose
    # natives QtQuick's JNI_OnLoad registers).
    for n in new_qt:
        dx = f"{MAC_QT}/lib/{n}-android-dependencies.xml"
        if os.path.exists(dx):
            for jar in re.findall(r'<jar bundling="1" file="([^"]+)"', open(dx).read()):
                shutil.copy2(f"{MAC_QT}/{jar}", f"{out}/libs/{os.path.basename(jar)}")
    log(f"libs.xml: {len(new_qt)} qt_libs, {len(new_bundled)} bundled_libs (plugins not preloaded)")
    log("gradle assembleRelease (plugins not preloaded)")
    subprocess.run(["./gradlew", "--no-daemon", "assembleRelease"], cwd=out, check=True, env=env)
    unsigned = f"{out}/build/outputs/apk/release/android-build-release-unsigned.apk"

    ks = f"{ROOT}/dist/keys/qtide.keystore"
    if not os.path.exists(ks):
        os.makedirs(os.path.dirname(ks), exist_ok=True)
        subprocess.run([f"{JAVA_HOME}/bin/keytool", "-genkeypair", "-keystore", ks, "-storepass", "qtide-dev",
                        "-keypass", "qtide-dev", "-alias", "qtide", "-dname", "CN=QtIDE dev,O=qt-android-fullport",
                        "-keyalg", "RSA", "-keysize", "3072", "-validity", "10000"], check=True)
    bt = f"{MAC_SDK}/build-tools/{BT}"
    aligned = f"{ROOT}/build/ide-apk/qtide-aligned.apk"
    final = f"{ROOT}/dist/Quarry-{version()[0]}{'-dev' if args.dev else ''}.apk"
    subprocess.run([f"{bt}/zipalign", "-f", "-p", "4", unsigned, aligned], check=True)
    subprocess.run([f"{JAVA_HOME}/bin/java", "-jar", f"{bt}/lib/apksigner.jar", "sign", "--ks", ks,
                    "--ks-pass", "pass:qtide-dev", "--out", final, aligned], check=True)
    log("done:", final, f"{os.path.getsize(final) >> 20} MiB")


if __name__ == "__main__":
    main()
