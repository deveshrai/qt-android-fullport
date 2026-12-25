#!/usr/bin/env python3
"""Collect the licenses of everything in the Quarry APK.

    scripts/collect-licenses.py [--table]

Writes build/licenses/: licenses.json (one record per component) and texts/ (each distinct
license text or notice once). scripts/package-ide-apk.py ships that folder; Help > Licenses in
the app shows it. --table also rewrites docs/THIRD-PARTY.md.

The records come from where each part says what it is, not from a list kept by hand:
  Qt            the SPDX documents Qt's build writes (sbom/), with the texts in its LICENSES/
  Qt Creator    the license files beside its third-party code
  Toolchain     toolchain-set/sources.lock (Termux recipes) and the notices in the packages
  Android       the NOTICE files of the NDK, the build tools and the command line tools
What a source gets wrong or leaves out is corrected in the tables below, with the reason.
"""
import argparse, glob, hashlib, json, os, re, shutil, subprocess, sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
HOME = os.path.expanduser("~")
QT_VER = "6.12.0"
OUT = f"{ROOT}/build/licenses"
QT = f"{ROOT}/sources/qt"
QTC = f"{ROOT}/sources/qtc"
USR = f"{ROOT}/dist/toolchain-set/usr"
SBOM = f"{ROOT}/dist/qt/{QT_VER}/android_arm64_v8a/sbom"
SDK = os.environ.get("ANDROID_SDK_ROOT", f"{HOME}/Library/Android/sdk")
NDK = f"{SDK}/ndk/27.3.13750724"
TERMUX = f"{ROOT}/build/termux-packages"
REPO = "https://github.com/deveshrai/qt-android-fullport"

GPL3X = "GPL-3.0-only WITH Qt-GPL-exception-1.0"
QT_LIB = "LGPL-3.0-only OR GPL-2.0-only OR GPL-3.0-only"

# Termux names licenses loosely; these are what the packages' own files say.
TOOL_LICENSE = {
    "bash": "GPL-3.0-or-later", "coreutils": "GPL-3.0-or-later", "diffutils": "GPL-3.0-or-later",
    "findutils": "GPL-3.0-or-later", "gawk": "GPL-3.0-or-later", "gdbm": "GPL-3.0-or-later",
    "grep": "GPL-3.0-or-later", "gzip": "GPL-3.0-or-later", "make": "GPL-3.0-or-later",
    "readline": "GPL-3.0-or-later", "sed": "GPL-3.0-or-later", "tar": "GPL-3.0-or-later",
    "which": "GPL-3.0-or-later", "git": "GPL-2.0-only", "pkg-config": "GPL-2.0-or-later",
    "openjdk-17": "GPL-2.0-only WITH Classpath-exception-2.0",
    "less": "GPL-3.0-or-later OR BSD-2-Clause",
    "attr": "GPL-2.0-or-later AND LGPL-2.1-or-later", "libacl": "GPL-2.0-or-later AND LGPL-2.1-or-later",
    "glib": "LGPL-2.1-or-later", "libgmp": "LGPL-3.0-or-later OR GPL-2.0-or-later",
    "libmpfr": "LGPL-3.0-or-later", "libiconv": "LGPL-2.1-or-later AND GPL-3.0-or-later",
    "procps": "GPL-2.0-or-later AND LGPL-2.1-or-later",
    "liblz4": "BSD-2-Clause AND GPL-2.0-or-later", "zstd": "BSD-3-Clause OR GPL-2.0-only",
    "liblzma": "0BSD", "xz-utils": "0BSD AND GPL-2.0-or-later",
    "libarchive": "BSD-2-Clause", "python": "PSF-2.0", "unzip": "Info-ZIP", "zip": "Info-ZIP",
    "fmt": "MIT", "libbz2": "bzip2-1.0.6", "libpng": "libpng-2.0", "zlib": "Zlib",
    "libjpeg-turbo": "IJG AND BSD-3-Clause AND Zlib", "libsqlite": "blessing",
    "libuv": "MIT AND BSD-2-Clause AND BSD-3-Clause AND ISC", "rhash": "0BSD",
    "ncurses": "X11-distribute-modifications-variant", "curl": "curl", "libcurl": "curl",
    "libffi": "MIT", "pcre2": "BSD-3-Clause WITH PCRE2-exception",
    **{n: "Apache-2.0 WITH LLVM-exception" for n in
       ("clang", "libllvm", "lld", "lldb", "llvm", "libcompiler-rt", "libc++")},
    "krb5": "MIT AND BSD-2-Clause AND BSD-3-Clause", "openssh": "SSH-OpenSSH AND BSD-2-Clause AND ISC",
    "ndk-sysroot": "Apache-2.0 AND BSD-3-Clause AND MIT",
    "libandroid-selinux": "LicenseRef-Public-Domain", "resolv-conf": "LicenseRef-Public-Domain",
}
SPDX_NAME = {"BSD 3-Clause": "BSD-3-Clause", "BSD 2-Clause": "BSD-2-Clause", "BSD": "BSD-3-Clause",
             "ZLIB": "Zlib", "Public Domain": "LicenseRef-Public-Domain"}
# Packages without their own notice: where theirs is.
SAME_AS = {"clang": "libllvm", "lld": "libllvm", "lldb": "libllvm", "llvm": "libllvm",
           "libcompiler-rt": "libllvm", "libc++": "libllvm", "curl": "libcurl", "file": "libmagic",
           "xz-utils": "liblzma", "aapt2": "aapt", "aidl": "aapt", "ncurses-utils": "ncurses",
           "ncurses-ui-libs": "ncurses", "ca-certificates-java": "ca-certificates"}

# Qt records that aren't in the APK: build tools' own bootstrap copies, test helpers.
QT_SKIP = re.compile(r"^(Bootstrap|Test|TestInternals|QDocCatch|FreetypePrivate|HarfbuzzPrivate|"
                     r"JpegPrivate|PngPrivate|CMake|Compiler|Linker|EGL|GLES|Wrap)")

# Third-party code compiled into Qt Creator (folder, name, license, copyright, license files).
P = "src/libs/3rdparty"
QTC_PARTS = [
    (f"{P}/bzip2", "bzip2", "bzip2-1.0.6", ["LICENSE"]),
    (f"{P}/cplusplus", "C++ front end by Roberto Raggi", "MIT", ["LICENSE.txt"]),
    (f"{P}/json", "JSON for Modern C++", "MIT", ["LICENSE.MIT"]),
    (f"{P}/libarchive", "libarchive", "BSD-2-Clause", ["COPYING"]),
    (f"{P}/libptyqt", "ptyqt", "MIT", ["LICENSE", "LICENSE-CONPTY"]),
    (f"{P}/libvterm", "libvterm", "MIT", ["LICENSE"]),
    (f"{P}/lua", "Lua", "MIT", ["LICENSE"]),
    (f"{P}/qtkeychain", "QtKeychain", "BSD-3-Clause", ["COPYING"]),
    (f"{P}/sol2", "sol2", "MIT", ["LICENSE.txt"]),
    (f"{P}/span", "span (Tristan Brindle)", "BSL-1.0", ["LICENSE_1_0.txt"]),
    (f"{P}/sqlite", "SQLite", "blessing", ["@blessing"]),
    (f"{P}/syntax-highlighting", "KSyntaxHighlighting", "MIT", ["COPYING"]),
    (f"{P}/tika", "Apache Tika MIME type definitions", "Apache-2.0", ["@Apache-2.0"]),
    (f"{P}/tl_expected", "tl::expected", "CC0-1.0", ["COPYING"]),
    (f"{P}/toml11", "toml11", "MIT", ["LICENSE"]),
    (f"{P}/ui_watchdog", "UiWatchdog", "MIT", ["LICENSE.txt"]),
    (f"{P}/xz", "XZ Utils (liblzma)", "0BSD", ["COPYING", "COPYING.0BSD"]),
    (f"{P}/yaml-cpp", "yaml-cpp", "MIT", ["LICENSE"]),
    (f"{P}/zlib", "zlib", "Zlib", ["LICENSE"]),
    ("src/libs/advanceddockingsystem", "Qt Advanced Docking System", "LGPL-2.1-or-later", ["LICENSE.LGPLv21"]),
    ("src/libs/qlitehtml/src/3rdparty/litehtml", "litehtml", "BSD-3-Clause", ["LICENSE"]),
    ("src/libs/qlitehtml/src/3rdparty/litehtml/src/gumbo", "Gumbo HTML parser", "Apache-2.0", ["LICENSE"]),
    ("src/plugins/terminal/shellintegrations", "Shell integration scripts (VS Code)", "MIT", ["LICENSE.vscode"]),
    ("src/share/3rdparty/cmake-helper", "cmake-conan", "MIT", ["LICENSE.conan"]),
    ("src/plugins/android/qrcodegen", "QR Code generator (Project Nayuki)", "MIT", ["#qrcodegen.hpp"]),
]


def log(*a):
    print("[licenses]", *a, flush=True)


class Collector:
    def __init__(self):
        self.records, self.texts = [], {}

    def text(self, body, label):
        body = body.replace("\r\n", "\n").strip("\n") + "\n"
        h = hashlib.sha256(body.encode()).hexdigest()[:12]
        if h not in self.texts:
            self.texts[h] = (re.sub(r"[^A-Za-z0-9.+-]+", "-", label).strip("-") + f"-{h[:6]}.txt", body)
        return self.texts[h][0]

    def add(self, group, name, license, texts, version="", copyright="", url="", source="", note=""):
        if not texts:
            sys.exit(f"no license text for {name} ({license})")
        self.records.append(dict(group=group, name=name, version=version, license=license,
                                 copyright=copyright.strip(), url=url, source=source, note=note,
                                 texts=list(dict.fromkeys(texts))))

    def write(self):
        shutil.rmtree(OUT, ignore_errors=True)
        os.makedirs(f"{OUT}/texts")
        for name, body in self.texts.values():
            with open(f"{OUT}/texts/{name}", "w") as f:
                f.write(body)
        with open(f"{OUT}/licenses.json", "w") as f:
            json.dump(self.records, f, indent=1, ensure_ascii=False)
            f.write("\n")


def read(p):
    with open(p, encoding="utf-8", errors="replace") as f:
        return f.read()


def spdx_texts():
    """SPDX id -> file, from this repository and Qt's sources."""
    found = {}
    for d in [f"{ROOT}/LICENSES", f"{QT}/LICENSES", *sorted(glob.glob(f"{QT}/*/LICENSES"))]:
        for f in glob.glob(f"{d}/*.txt"):
            found.setdefault(os.path.basename(f)[:-4], f)
    return found


def texts_for(c, expression, spdx, required=True):
    out = []
    for i in re.findall(r"[A-Za-z0-9.+-]+", expression):
        if i in ("AND", "OR", "WITH") or i == "LicenseRef-Qt-Commercial":
            continue
        for name in (i, i.replace("-or-later", "-only"), i + "-only"):
            if name in spdx:
                out.append(c.text(read(spdx[name]), name))
                break
        else:
            if required:
                sys.exit(f"no text for license id {i} (in {expression})")
    return out


def comment_text(p):
    """The comment at the top of a source file, without its decoration."""
    m = re.match(r"\s*/\*(.*?)\*/", read(p), re.S)
    return re.sub(r"(?m)^ \* ?", "", m.group(1)).strip()


def quarry(c, spdx):
    ver = read(f"{ROOT}/VERSION").strip()
    own = "Copyright (C) 2026 Quarry contributors"
    c.add("Quarry", "Quarry", GPL3X, texts_for(c, GPL3X, spdx), ver, own, REPO, REPO,
          "The IDE: Qt Creator with Quarry's changes and additions.")
    c.add("Quarry", "Quarry's samples", "MIT OR Apache-2.0", texts_for(c, "MIT OR Apache-2.0", spdx), ver,
          own, f"{REPO}/tree/main/samples/quarry", note="The projects copied to ~/projects. Use their code in "
          "your own apps, open or closed source.")
    c.add("Quarry", "llama.cpp and ggml (in the Assistant and Pop Stencil samples)", "MIT",
          [c.text(read(f"{ROOT}/samples/quarry/Assistant/3rdparty/llama.cpp/LICENSE"), "llama.cpp")], "1.2.0",
          "Copyright (c) 2023-2026 The ggml authors", "https://github.com/ggml-org/llama.cpp")
    c.add("Quarry", "Lucide icons (in several samples)", "ISC AND MIT",
          [c.text(read(f"{ROOT}/samples/quarry/MusicPlayer/icons/LICENSE-Lucide.txt"), "Lucide")], "0.460.0",
          "Copyright (c) Lucide Contributors 2022; portions Cole Bemis 2013-2022", "https://lucide.dev")
    c.add("Quarry", "flower.jpg (in the Pop Stencil sample)", "BSD-3-Clause",
          texts_for(c, "BSD-3-Clause", spdx), QT_VER, "Copyright (C) The Qt Company Ltd.", "https://www.qt.io")


def fonts(c):
    for name, f, url in (("Noto Sans Symbols 2", "NotoSansSymbols2", "https://github.com/notofonts/symbols"),
                         ("Noto Sans Math", "NotoSansMath", "https://github.com/notofonts/math"),
                         ("JetBrains Mono", "JetBrainsMono", "https://github.com/JetBrains/JetBrainsMono"),
                         ("Fira Code", "FiraCode", "https://github.com/tonsky/FiraCode")):
        t = read(f"{ROOT}/assets/fonts/OFL-{f}.txt")
        c.add("Fonts", name, "OFL-1.1", [c.text(t, f"OFL-{f}")], copyright=t.splitlines()[0], url=url)
    t = read(f"{ROOT}/dist/qtcreator/share/qtcreator/fonts/SourceCodePro.txt")
    c.add("Fonts", "Source Code Pro", "OFL-1.1", [c.text(t, "OFL-SourceCodePro")],
          copyright=next((l for l in t.splitlines() if l.startswith("Copyright")), ""),
          url="https://github.com/adobe-fonts/source-code-pro")


def qtcreator(c, spdx):
    c.add("Qt Creator", "Qt Creator", GPL3X, [c.text(read(f"{QTC}/LICENSES/LICENSE.GPL3-EXCEPT"), "GPL3-EXCEPT")],
          "20.0.2", "Copyright (C) The Qt Company Ltd. and other contributors", "https://www.qt.io/product/development-tools",
          "https://download.qt.io/official_releases/qtcreator/20.0/20.0.2/qt-creator-opensource-src-20.0.2.tar.xz",
          "With the changes in patches/qtcreator.")
    for folder, name, lic, files in QTC_PARTS:
        t = []
        for f in files:
            if f.startswith("@"):
                t += texts_for(c, f[1:], spdx)
            elif f.startswith("#"):
                t.append(c.text(comment_text(f"{QTC}/{folder}/{f[1:]}"), name))
            else:
                t.append(c.text(read(f"{QTC}/{folder}/{f}"), f"{name}-{f}"))
        body = "\n".join(c_body for n, c_body in c.texts.values() if n in t)
        cr = [l.strip(" *") for l in body.splitlines() if re.match(r"[\s*]*(Copyright|\(C\))\b.*\d", l, re.I)]
        c.add("Qt Creator", name, lic, t, copyright="\n".join(dict.fromkeys(cr[:4])))


def qt(c, spdx):
    mods = [os.path.basename(f).removesuffix(f"-{QT_VER}.spdx") for f in sorted(glob.glob(f"{SBOM}/*.spdx"))]
    src = f"https://download.qt.io/official_releases/qt/6.12/{QT_VER}/single/qt-everywhere-src-{QT_VER}.tar.xz"
    c.add("Qt", "Qt libraries", QT_LIB, texts_for(c, QT_LIB, spdx), QT_VER,
          "Copyright (C) The Qt Company Ltd. and other contributors", "https://www.qt.io", src,
          "Modules: " + ", ".join(m for m in mods if m != "qtactiveqt") + ". With the changes in patches/qtbase. "
          "Apps you build contain these libraries: to pass such an app on, follow the LGPL (keep its notices, "
          "offer Qt's source, and let people replace the Qt libraries).")
    c.add("Qt", "Qt's tools (moc, qmake, androiddeployqt, Designer, qmlls and others)", GPL3X,
          texts_for(c, GPL3X, spdx), QT_VER, "Copyright (C) The Qt Company Ltd. and other contributors",
          "https://www.qt.io", src, "The exception keeps what the tools generate free of the GPL.")
    c.add("Qt", "Qt documentation", "GFDL-1.3-no-invariants-only", texts_for(c, "GFDL-1.3-no-invariants-only", spdx),
          QT_VER, "Copyright (C) The Qt Company Ltd.", "https://doc.qt.io", src)
    c.add("Qt", "Qt examples", "BSD-3-Clause", texts_for(c, "BSD-3-Clause", spdx), QT_VER,
          "Copyright (C) The Qt Company Ltd.", "https://doc.qt.io/qt-6/qtexamples.html", src)
    seen = {}
    for f in sorted(glob.glob(f"{SBOM}/*.spdx")):
        module = os.path.basename(f).removesuffix(f"-{QT_VER}.spdx")
        for b in re.split(r"\n(?=PackageName: )", read(f))[1:]:
            g = lambda k: (re.search(rf"^{k}: (.*)$", b, re.M) or [0, ""])[1]
            name, lic = g("PackageName"), g("PackageLicenseConcluded")
            if "Qt-Commercial" in lic or lic in ("", "NOASSERTION") or QT_SKIP.match(name):
                continue
            short = re.sub(r"^.*_Attribution_|^Bundled", "", name)
            cr = re.search(r"^PackageCopyrightText: (?:<text>(.*?)</text>|(.*?)$)", b, re.M | re.S)
            cr = (cr[1] or cr[2] or "").strip() if cr else ""
            v, url = g("PackageVersion"), g("PackageDownloadLocation")
            key = (short.lower(), lic)
            if key in seen:
                continue
            seen[key] = True
            v = "" if "+" in v or v in ("NOASSERTION", "unknown") else re.sub(r"^([0-9a-f]{10})[0-9a-f]{30}$", r"\1", v)
            c.add("Qt", short, lic, texts_for(c, lic, spdx), v,
                  "" if cr in ("NOASSERTION", "NONE") else cr, "" if url.startswith(("NO", "git:")) else url,
                  note=f"In {module}.")


def toolchain(c, spdx):
    sources = json.load(open(f"{ROOT}/toolchain-set/sources.lock"))
    commit = subprocess.run(["git", "-C", TERMUX, "rev-parse", "origin/HEAD"], capture_output=True, text=True).stdout.strip()

    def shared(name):  # Termux's copies of common licenses, which its packages link to
        return subprocess.run(["git", "-C", TERMUX, "show", f"{commit}:packages/termux-licenses/LICENSES/{name}"],
                              capture_output=True, text=True, check=True).stdout

    for name, s in sources.items():
        lic = TOOL_LICENSE.get(name) or TOOL_LICENSE.get(SAME_AS.get(name, "")) or \
            " AND ".join(SPDX_NAME.get(x.strip(), x.strip()) for x in s["license"].split(","))
        d = f"{USR}/share/doc/{SAME_AS.get(name, name)}"
        texts = []
        for f in sorted(glob.glob(f"{d}/*")):
            base = os.path.basename(f)
            if not re.match(r"(copyright|copying|licen[cs]e|notice)", base, re.I):
                continue
            if os.path.islink(f) and "LICENSES/" in os.readlink(f):
                t = os.path.basename(os.readlink(f))
                texts.append(c.text(shared(t), t[:-4]))
            elif os.path.isfile(f):
                texts.append(c.text(read(f), f"{name}-{base}"))
        note = ""
        if name == "openjdk-17":
            legal = {}
            for f in sorted(glob.glob(f"{USR}/lib/jvm/java-17-openjdk/legal/*/*")):
                if os.path.isfile(f):
                    legal.setdefault(read(f), os.path.basename(f))
            body = "\n\n".join(f"======== {n} ========\n\n{t}" for t, n in legal.items())
            texts.append(c.text(body, "openjdk-17-legal"))
            note = "The Classpath exception keeps the GPL away from programs that only run on it or link to it."
        elif name == "ninja":
            note = "Built from its source with the changes in patches/ninja."
        elif name == "termux-exec":
            texts += texts_for(c, "Apache-2.0", spdx)
        if not texts:  # the package has no notice of its own
            texts = texts_for(c, lic, spdx)
            log("no notice in the package, using the standard text:", name, lic)
        src = "\n".join([x["url"].removeprefix("git+") for x in s["source"]] +
                        [f"https://github.com/termux/termux-packages/tree/{s['commit']}/packages/{s['recipe']}"])
        c.add("Tools", name, lic, texts, s["version"], url=s["homepage"], source=src, note=note)


def android(c, spdx):
    aosp = "Copyright (C) The Android Open Source Project"
    c.add("Android", "Android NDK (system headers and libraries, CMake files)", "Apache-2.0 AND BSD-3-Clause AND MIT",
          [c.text(read(f"{NDK}/NOTICE"), "NDK-NOTICE"), c.text(read(f"{NDK}/NOTICE.toolchain"), "NDK-NOTICE.toolchain")],
          "27.3.13750724", aosp, "https://developer.android.com/ndk", "https://android.googlesource.com/platform/ndk/")
    c.add("Android", "Android API definitions (android.jar)", "Apache-2.0 AND GPL-2.0-only WITH Classpath-exception-2.0",
          [*texts_for(c, "Apache-2.0", spdx), c.text(read(f"{USR}/lib/jvm/java-17-openjdk/legal/java.base/LICENSE"), "GPL-2.0-with-Classpath-exception")],
          "API 37", aosp, "https://source.android.com", "https://android.googlesource.com/platform/frameworks/base/\n"
          "https://android.googlesource.com/platform/libcore/",
          "Empty versions of Android's public classes, to compile against. The java.* classes come from OpenJDK.")
    n = read(f"{SDK}/build-tools/37.0.0/NOTICE.txt")
    c.add("Android", "D8/R8 and apksigner (Android build tools)", "BSD-3-Clause AND Apache-2.0", [c.text(n, "build-tools-NOTICE")],
          "37.0.0", "Copyright (c) 2016, the R8 project authors. " + aosp, "https://r8.googlesource.com/r8",
          "https://r8.googlesource.com/r8\nhttps://android.googlesource.com/platform/tools/apksig/")
    c.add("Android", "sdkmanager and its libraries (Android command line tools)", "Apache-2.0",
          [c.text(read(f"{SDK}/cmdline-tools/latest/NOTICE.txt"), "cmdline-tools-NOTICE"), *texts_for(c, "Apache-2.0", spdx)],
          re.search(r"Pkg.Revision=(.*)", read(f"{SDK}/cmdline-tools/latest/source.properties"))[1].strip(), aosp,
          "https://developer.android.com/tools/sdkmanager", "https://android.googlesource.com/platform/tools/base/")
    a = texts_for(c, "Apache-2.0", spdx)
    c.add("Android", "AndroidX libraries (core, lifecycle, and what they need)", "Apache-2.0", a, "core 1.17.0", aosp,
          "https://developer.android.com/jetpack/androidx")
    c.add("Android", "Kotlin standard library and coroutines", "Apache-2.0", a, "2.2.10, 1.8.1",
          "Copyright 2010-2025 JetBrains s.r.o. and Kotlin contributors", "https://kotlinlang.org")
    c.add("Android", "Guava ListenableFuture, JSpecify", "Apache-2.0", a, "1.0, 1.0.0",
          "Copyright The Guava Authors; Copyright The JSpecify Authors", "https://github.com/google/guava")
    ver = re.search(r"(?m)^VER=[\"']?([\d.]+)", read(f"{ROOT}/scripts/build-openssl-android.sh"))
    c.add("Android", "OpenSSL (in Quarry, and in apps you build that use Qt Network)", "Apache-2.0", a, ver[1] if ver else "3.6.3",
          "Copyright (c) 1998-2026 The OpenSSL Project Authors", "https://openssl-library.org",
          f"https://github.com/openssl/openssl/releases/download/openssl-{ver[1] if ver else '3.6.3'}/openssl-{ver[1] if ver else '3.6.3'}.tar.gz")


def table(c):
    lines = ["# What is in the Quarry APK", "",
             "Written by `scripts/collect-licenses.py --table`: change that, not this file. The full texts are in",
             "the app, under **Help › Licenses…**. How the licenses fit together is in [LICENSING.md](LICENSING.md).", ""]
    for group in dict.fromkeys(r["group"] for r in c.records):
        rs = [r for r in c.records if r["group"] == group]
        lines += [f"## {group} ({len(rs)})", "", "| Component | Version | License |", "|---|---|---|"]
        for r in rs:
            n = f"[{r['name']}]({r['url']})" if r["url"] else r["name"]
            lines.append(f"| {n} | {r['version']} | {r['license']} |")
        lines.append("")
    with open(f"{ROOT}/docs/THIRD-PARTY.md", "w") as f:
        f.write("\n".join(lines))


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--table", action="store_true", help="also rewrite docs/THIRD-PARTY.md")
    args = ap.parse_args()
    c, spdx = Collector(), spdx_texts()
    quarry(c, spdx)
    qtcreator(c, spdx)
    qt(c, spdx)
    toolchain(c, spdx)
    android(c, spdx)
    fonts(c)
    c.write()
    if args.table:
        table(c)
    print(f"[licenses] {len(c.records)} components, {len(c.texts)} texts, "
          f"{sum(len(t[1]) for t in c.texts.values()) >> 10} KiB")


if __name__ == "__main__":
    main()
