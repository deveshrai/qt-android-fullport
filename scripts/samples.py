#!/usr/bin/env python3
"""Build every Qt example on the device with QtIDE's toolchain, then install and run each one.

    scripts/samples.py list            write samples/list.txt (the examples of shipped modules)
    scripts/samples.py push            copy sources + samples/build-sample.sh into io.qtide's $HOME
    scripts/samples.py build [names]   build on-device (resumable; samples/results-build.tsv)
    scripts/samples.py run [names]     install, launch and check each built APK (results-run.tsv)
    scripts/samples.py all [names]     build, then run each example and delete its APK on the device
    scripts/samples.py report          write docs/SAMPLES.md

Builds run in the app's own context (run-as io.qtide) with QtIDE's environment.
"""
import os, re, subprocess, sys, tarfile, time

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ADB = os.environ.get("ADB", os.path.expanduser("~/Library/Android/sdk/platform-tools/adb"))
QTSRC = f"{ROOT}/sources/qt"
MODULES = ["qtbase", "qtdeclarative", "qtsvg", "qt5compat", "qttools", "qttasktree"]
LIST = f"{ROOT}/samples/list.txt"
BUILD_TSV = f"{ROOT}/samples/results-build.tsv"
RUN_TSV = f"{ROOT}/samples/results-run.tsv"
DEV_HOME = "/data/data/io.qtide/files/home"
DEV_SAMPLES = f"{DEV_HOME}/samples"
SHOTS = f"{ROOT}/build/sample-shots"


def sh(cmd, **kw):
    return subprocess.run(cmd, text=True, capture_output=True, **kw)


def qtide(cmd, timeout=None):
    return sh([f"{ROOT}/scripts/qtide-shell.sh", cmd], timeout=timeout)


def examples():
    out = []
    for m in MODULES:
        base = f"{QTSRC}/{m}/examples"
        for dirpath, dirnames, files in os.walk(base):
            dirnames.sort()
            if "CMakeLists.txt" not in files:
                continue
            with open(f"{dirpath}/CMakeLists.txt", errors="replace") as f:
                if not re.search(r"^\s*project\s*\(", f.read(), re.M):
                    continue
            rel = os.path.relpath(dirpath, QTSRC)
            out.append(rel)
            dirnames[:] = []  # sub-projects belong to this example
    return out


def name_of(rel):
    return rel.replace("/examples/", "/").replace("/", "_")


def read_tsv(path):
    rows = {}
    if os.path.exists(path):
        for line in open(path):
            parts = line.rstrip("\n").split("\t")
            if len(parts) >= 2:
                rows[parts[0]] = parts
    return rows


def cmd_list():
    ex = examples()
    os.makedirs(os.path.dirname(LIST), exist_ok=True)
    with open(LIST, "w") as f:
        for rel in ex:
            f.write(f"{name_of(rel)}\t{rel}\n")
    print(f"{len(ex)} examples -> {os.path.relpath(LIST, ROOT)}")


def load_list():
    return [line.rstrip("\n").split("\t") for line in open(LIST)]


def cmd_push():
    tmp = f"{ROOT}/build/samples-src.tar.gz"
    with tarfile.open(tmp, "w:gz") as t:
        shared = set()
        for _, rel in load_list():
            t.add(f"{QTSRC}/{rel}", arcname=f"src/{rel}")
            # Examples share code through ../shared (add_subdirectory) directories.
            parts = rel.split("/")
            for i in range(2, len(parts)):
                sh = "/".join(parts[:i] + ["shared"])
                if os.path.isdir(f"{QTSRC}/{sh}") and sh not in shared:
                    shared.add(sh)
                    t.add(f"{QTSRC}/{sh}", arcname=f"src/{sh}")
        t.add(f"{ROOT}/samples/build-sample.sh", arcname="build-sample.sh")
    with open(tmp, "rb") as f:
        subprocess.run([ADB, "shell", f"run-as io.qtide sh -c 'mkdir -p {DEV_SAMPLES} && cat > {DEV_SAMPLES}/src.tar.gz'"],
                       stdin=f, check=True)
    r = qtide(f"cd {DEV_SAMPLES} && rm -rf src && tar xzf src.tar.gz && rm src.tar.gz && chmod +x build-sample.sh && ls src")
    print(r.stdout, r.stderr[-2000:])


def cmd_build(only, run=False):
    """run=True: install/launch each APK right after it builds, then delete it on the device."""
    done = read_tsv(BUILD_TSV)
    runs = read_tsv(RUN_TSV)
    todo = [(n, rel) for n, rel in load_list() if (not only or n in only) and (only or n not in done)]
    print(f"building {len(todo)} examples on the device")
    for i, (n, rel) in enumerate(todo, 1):
        t0 = time.time()
        try:
            r = qtide(f"JOBS=4 {DEV_SAMPLES}/build-sample.sh {n} {DEV_SAMPLES}/src/{rel} {DEV_SAMPLES}", timeout=3600)
            m = re.search(r"^RESULT (\S+) (\S+) (\d+) (.*)$", r.stdout, re.M)
            status, secs, detail = (m.group(2), m.group(3), m.group(4)) if m else ("HARNESS_FAIL", str(int(time.time() - t0)), (r.stdout + r.stderr)[-300:].replace("\n", " "))
        except subprocess.TimeoutExpired:
            status, secs, detail = "TIMEOUT", "3600", ""
        done[n] = [n, status, secs, detail]
        with open(BUILD_TSV, "w") as f:
            for row in done.values():
                f.write("\t".join(row) + "\n")
        print(f"[{i}/{len(todo)}] {n}: {status} ({secs}s) {detail if status != 'OK' else ''}", flush=True)
        if run and status == "OK":
            for apk in sorted(set(detail.split(","))):
                try:
                    run_apk(apk, runs)
                finally:
                    qtide(f"rm -f {apk}")


def run_apk(apk, runs):
    """Pull one APK the device built, install it, launch it, check it, uninstall it."""
    label = os.path.basename(apk)[:-4]
    local = f"{ROOT}/build/sample-apks/{label}.apk"
    os.makedirs(os.path.dirname(local), exist_ok=True)
    os.makedirs(SHOTS, exist_ok=True)
    with open(local, "wb") as f:
        subprocess.run([ADB, "exec-out", "run-as", "io.qtide", "cat", apk], stdout=f, check=True)
    pkg = re.search(r"package: name='([^']+)'", sh([os.path.expanduser("~/Library/Android/sdk/build-tools/37.0.0/aapt2"), "dump", "badging", local]).stdout)
    pkg = pkg.group(1) if pkg else "?"
    inst = sh([ADB, "install", "--no-incremental", "-r", "-g", local])
    if "INSTALL_FAILED_UPDATE_INCOMPATIBLE" in inst.stdout + inst.stderr:
        sh([ADB, "uninstall", pkg])  # left over from another signing key
        inst = sh([ADB, "install", "--no-incremental", "-r", "-g", local])
    if "Success" not in inst.stdout:
        status, detail = "INSTALL_FAIL", (inst.stdout + inst.stderr).strip()[-200:]
    else:
        sh([ADB, "logcat", "-c", "-b", "all"])
        sh([ADB, "shell", "monkey", "-p", pkg, "-c", "android.intent.category.LAUNCHER", "1"])
        time.sleep(8)
        alive = sh([ADB, "shell", "pidof", pkg]).stdout.strip()
        crash = sh([ADB, "logcat", "-d", "-b", "crash"]).stdout
        anr = "ANR in " + pkg in sh([ADB, "logcat", "-d", "-b", "system"]).stdout
        fatal = re.search(rf"(Fatal signal.*\({re.escape(pkg)}\)|FATAL EXCEPTION.*\n.*Process: {re.escape(pkg)})", crash)
        with open(f"{SHOTS}/{label}.png", "wb") as f:
            subprocess.run([ADB, "exec-out", "screencap", "-p"], stdout=f)
        if fatal:
            status, detail = "CRASH", fatal.group(0).splitlines()[0][:200]
        elif anr:
            status, detail = "ANR", ""
        elif alive:
            status, detail = "RUNNING", ""
        else:  # console examples finish by themselves
            status, detail = "EXITED", "no crash"
        sh([ADB, "shell", "am", "force-stop", pkg])
        sh([ADB, "uninstall", pkg])
    os.remove(local)
    runs[label] = [label, status, pkg, detail]
    with open(RUN_TSV, "w") as f:
        for r in runs.values():
            f.write("\t".join(r) + "\n")
    print(f"    run {label}: {status} {detail}", flush=True)


def cmd_run(only):
    builds = read_tsv(BUILD_TSV)
    runs = read_tsv(RUN_TSV)
    for n, row in builds.items():
        if row[1] != "OK" or (only and n not in only) or (not only and n in runs):
            continue
        for apk in sorted(set(row[3].split(","))):
            run_apk(apk, runs)


def cmd_report():
    builds, runs = read_tsv(BUILD_TSV), read_tsv(RUN_TSV)
    lst = load_list()
    from collections import Counter
    bc = Counter(r[1] for r in builds.values())
    rc = Counter(r[1] for r in runs.values())
    lines = ["# Samples: Qt examples built and run on-device", "",
             "Every example of the Qt modules QtIDE ships, built **on the device** with QtIDE's",
             "toolchain (`scripts/samples.py`), then installed, launched and checked for crashes.", "",
             f"Examples: {len(lst)}. Build: " + ", ".join(f"{k} {v}" for k, v in sorted(bc.items())) + ".",
             "Run: " + ", ".join(f"{k} {v}" for k, v in sorted(rc.items())) + ".", "",
             "RUNNING: the app was alive 8 s after launch with no crash or ANR (screenshots in",
             "`build/sample-shots`). EXITED: console examples that finish by themselves, with no crash.", "",
             "Skip reasons:", "",
             "- `not-for-android`: the example's CMake rejects Android, or it is Direct3D/Metal-only",
             "  (Qt adds those only on Windows/Apple), or it needs a desktop process model (D-Bus peers).",
             "- `needs:<Module>`: a module this Qt does not ship for Android (DBus, Designer).",
             "- `qt-feature:sctp`: SCTP is off in standard Qt builds too.",
             "- `no-app`: the CMake project only builds a plugin/QML module; the Java/Kotlin variants",
             "  of the Android examples are Android Studio projects.",
             "- `upstream:example-outdated`: fails the same way against the official Qt 6.12.0 SDK.", "",
             "The `qtquickview` and `qtabstract*model` CMake targets show an empty Qt activity: they",
             "are the QML halves of Android Studio examples that embed them through QtQuickView.", "",
             "| Example | Build | Time (s) | Run | Notes |", "|---|---|---|---|---|"]
    for n, rel in lst:
        b = builds.get(n, [n, "—", "", ""])
        apps = [r for k, r in runs.items() if k == n or k.startswith(n + "-")]
        run = ", ".join(r[1] for r in apps) if apps else "—"
        note = b[3] if b[1] not in ("OK",) else "; ".join(r[3] for r in apps if r[3] and r[3] != "no crash")
        note = note.replace("|", "/")[:120]
        if note.startswith("/data/"):
            note = "see log"
        lines.append(f"| `{rel}` | {b[1]} | {b[2]} | {run} | {note} |")
    with open(f"{ROOT}/docs/SAMPLES.md", "w") as f:
        f.write("\n".join(lines) + "\n")
    print("docs/SAMPLES.md written")


if __name__ == "__main__":
    cmd = sys.argv[1] if len(sys.argv) > 1 else "list"
    rest = set(sys.argv[2:])
    {"list": cmd_list, "push": cmd_push, "report": cmd_report}.get(cmd, lambda: None)() if cmd in ("list", "push", "report") \
        else {"build": cmd_build, "run": cmd_run, "all": lambda r: cmd_build(r, run=True)}[cmd](rest)
