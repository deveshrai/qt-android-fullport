#!/usr/bin/env python3
"""Drive Quarry's interface on a device or emulator, through src/app/quarry_uitest.cpp.

    scripts/uitest.py menus                 list the menu bar's items
    scripts/uitest.py cmd "<command>"       send one command (see quarry_uitest.cpp)
    scripts/uitest.py all-menus OUT [REGEX] trigger every enabled item (whose path matches),
                                            record what opens, photograph it, close it again
    scripts/uitest.py all-buttons OUT [REGEX]  the same for the tool buttons on screen

    scripts/uitest.py stalls [MS]           when the interface stopped for at least MS (default 60)
                                            since the last time, and what it was doing

UITEST_TAP="x y" taps there before each item, to give the editor its focus back.

Needs a test build: QUARRY_UITEST=ON scripts/build-qtcreator-android.sh, then
scripts/package-ide-apk.py --dev. ANDROID_SERIAL picks the device.
"""
import json, os, re, subprocess, sys, time

ADB = os.environ.get("ADB", os.path.expanduser("~/Library/Android/sdk/platform-tools/adb"))
DIR = "/data/data/io.qtide/files/.qtide/uitest"


def adb(*a, data=None, timeout=60):
    return subprocess.run([ADB, *a], input=data, capture_output=True, timeout=timeout).stdout


def shell(cmd, **kw):
    return adb("shell", cmd, **kw).decode(errors="replace")


def ask(command, timeout=20):
    """Send a command; None when Quarry doesn't answer in time (it hangs, or is gone)."""
    adb("shell", f"run-as io.qtide sh -c 'mkdir -p {DIR}; rm -f {DIR}/out; cat > {DIR}/in.part && mv {DIR}/in.part {DIR}/in'",
        data=command.encode() + b"\n")
    end = time.time() + timeout
    while time.time() < end:
        out = adb("exec-out", f"run-as io.qtide cat {DIR}/out 2>/dev/null")
        if out.strip().endswith(b"}"):
            return json.loads(out)["result"]
        time.sleep(0.15)
    return None


def pid():
    return shell("pidof io.qtide").strip()


def shot(path):
    with open(path, "wb") as f:
        f.write(adb("exec-out", "screencap", "-p"))


def top_activity():
    m = re.search(r"topResumedActivity=.*? (\S+/\S+)", shell("dumpsys activity activities"))
    return m.group(1) if m else ""


def crashes(since):
    log = shell(f"logcat -d -T '{since}' -v brief")
    return [l for l in log.splitlines()
            if re.search(r"F/(libc|DEBUG|AndroidRuntime)|E/AndroidRuntime|SOFT ASSERT|QTC_ASSERT|ANR in", l)][:8]


def step(kind, target, out, n, settle):
    if os.environ.get("UITEST_TAP"):  # "x y": give the editor back its focus first
        shell(f"input tap {os.environ['UITEST_TAP']}"); time.sleep(0.7)
    since = shell("date '+%m-%d %H:%M:%S.000'").strip()
    before = pid()
    reply = ask(f"{kind} {target}")
    time.sleep(settle)
    windows = ask("windows")
    act = top_activity()
    r = {"n": n, "target": target, "reply": reply, "windows": windows, "crash": crashes(since)}
    r["shot"] = f"{n:03d}.png"
    shot(f"{out}/{r['shot']}")
    if not act.startswith("io.qtide"):
        r["left"] = act
        shell("input keyevent BACK"); time.sleep(1)
        if not top_activity().startswith("io.qtide"):
            shell("monkey -p io.qtide 1"); time.sleep(2)
    if pid() != before:
        r["died"] = True
        return r
    if ask("close") is None:
        r["hung"] = True
    return r


def run_all(kind, items, out, settle=1.8):
    os.makedirs(out, exist_ok=True)
    results = []
    for n, (label, target) in enumerate(items):
        r = step(kind, target, out, n, settle)
        r["label"] = label
        results.append(r)
        w = "; ".join(f"{x['class'].split('::')[-1]} '{x['title']}'" + ("" if x["onscreen"] else " OFF SCREEN")
                      + (f" CUT {x['cut']}" if x["cut"] else "") for x in (r["windows"] or []))
        flags = " ".join(k.upper() for k in ("died", "hung", "left") if r.get(k)) + (" CRASH/ASSERT " + r["crash"][0][:160] if r["crash"] else "")
        print(f"{n:3} {label}  ->  {r['reply']}  {w}  {flags}", flush=True)
        with open(f"{out}/results.json", "w") as f:
            json.dump(results, f, indent=1)
        if r.get("died") or r.get("hung"):
            print("stopping: Quarry has to be started again")
            return False
    return True


# Tested by hand: they end the session, close the file the others need, or change every key.
SKIP = re.compile(r"^File>(Exit|Restart|Recent|Sessions|Close)|Show Menu Bar|FakeVim")


SKIP_BUTTONS = re.compile(r"^(Run|Build Project|Start Debugging|Export)")  # tested through the menus


ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
_libs, _names = {}, {}


def library(name):
    """The library with its symbols, as built on this computer."""
    if not _libs:
        for top in ("dist/qt/6.12.0/android_arm64_v8a", "build/qtc-android"):
            for d, _, files in os.walk(f"{ROOT}/{top}"):
                for f in files:
                    if f.endswith(".so") and f not in _libs and "android-build" not in d:
                        _libs[f] = os.path.join(d, f)
    return _libs.get(name)


def symbolize(frames):
    """Fill _names for these "lib+offset symbol" frames."""
    tool = subprocess.run(f"ls -d {os.path.expanduser('~/Library/Android/sdk/ndk')}/*/toolchains/llvm/prebuilt/*/bin/llvm-symbolizer",
                          shell=True, capture_output=True, text=True).stdout.split("\n")[0]
    by_lib = {}
    for f in set(frames) - _names.keys():
        at, _, sym = f.partition(" ")
        _names[f] = sym or at
        lib, _, off = at.rpartition("+")
        if library(lib):
            by_lib.setdefault(lib, []).append((f, off))
    for lib, todo in by_lib.items():
        # A return address is the instruction after the call.
        out = subprocess.run([tool, "--obj=" + library(lib), "--no-inlines"],
                             input="\n".join(hex(int(o, 16) - 1) for _, o in todo), capture_output=True, text=True).stdout
        for (f, _), part in zip(todo, out.split("\n\n")):
            sym = re.sub(r"\(.*", "", part.split("\n")[0])
            if sym and not sym.startswith("??"):
                _names[f] = sym
    mangled = [f for f, n in _names.items() if n.startswith("_Z")]
    if mangled:
        out = subprocess.run(["c++filt", "-p"], input="\n".join(_names[f] for f in mangled), capture_output=True, text=True).stdout.splitlines()
        _names.update(zip(mangled, out))


# Frames that say nothing: how Qt passes events on.
DULL = re.compile(r"QMetaObject|doActivate|QObject::event$|notify|sendEvent|sendSpontaneousEvent|QEventLoop|processEvents|"
                  r"sendPostedEvents|QWidget::event$|QApplicationPrivate|QtPrivate::|std::|__start_thread|__pthread_start|"
                  r"QCoreApplication|QWindowSystemInterface|QGuiApplicationPrivate|QUnixEventDispatcher|QAndroid.*Dispatcher|startMainMethod|^main$|"
                  r"^QAbstractScrollArea|^QFrame::event|__epoll|clock_nanosleep|^syscall$|^poll$|__ppoll|^ppoll$")


def stalls(least=60):
    r = ask("stalls", 60) or {}
    symbolize([f for s in r.get("stalls", []) if s["ms"] >= least for st in s["stacks"] for f in st.split("\n")])
    for s in r.get("stalls", []):
        if s["ms"] < least:
            continue
        ago = (r["now"] - s["at"]) / 1000
        print(f"== {s['ms']} ms, {ago:.1f} s ago")
        seen = {}
        for st in s["stacks"]:
            names = [_names[f] for f in st.split("\n")]
            short = [n for n in names if not DULL.search(n)]
            key = "\n".join("     " + n[:110] for n in (short[:int(os.environ.get('DEPTH', 16))] or names[:8]))
            seen[key] = seen.get(key, 0) + 1
        for key, n in sorted(seen.items(), key=lambda x: -x[1])[:int(os.environ.get("STACKS", 3))]:
            print(f"  {n} of {len(s['stacks'])}:\n{key}")
    print("input:", "  ".join(f"{k}: {v['n']} median {v['median']} p95 {v['p95']} max {v['max']} ms" for k, v in r.get("delays", {}).items()))
    return r


def why(least=60, top=12):
    """The same by function: in what share of a stall's samples each took part."""
    r = ask("stalls", 60) or {}
    symbolize([f for s in r.get("stalls", []) if s["ms"] >= least for st in s["stacks"] for f in st.split("\n")])
    for s in r.get("stalls", []):
        if s["ms"] < least:
            continue
        count = {}
        for st in s["stacks"]:
            for n in {_names[f] for f in st.split("\n")}:
                if not DULL.search(n) and not re.match(r"lib(art|c)\.so\+|[0-9a-f]+$|\?", n):
                    count[n] = count.get(n, 0) + 1
        java = sum("libart.so" in st for st in s["stacks"][0:]) if s["stacks"] else 0
        print(f"== {s['ms']} ms, {(r['now'] - s['at']) / 1000:.1f} s ago, {len(s['stacks'])} samples")
        for n, c in sorted(count.items(), key=lambda x: -x[1])[:top]:
            print(f"   {100 * c // len(s['stacks']):3}% {n[:130]}")
    print("input:", "  ".join(f"{k}: {v['n']} median {v['median']} p95 {v['p95']} max {v['max']} ms" for k, v in r.get("delays", {}).items()))


def main():
    what = sys.argv[1] if len(sys.argv) > 1 else "help"
    if what == "menus":
        for m in ask("menus", 60) or []:
            print(("  " if m["enabled"] else "- ") + m["path"] + ("  >" if m["menu"] else "")
                  + (f"  [{m['shortcut']}]" if m["shortcut"] else "") + ("  (on)" if m["checked"] else ""))
    elif what == "stalls":
        stalls(int(sys.argv[2]) if len(sys.argv) > 2 else 60)
    elif what == "why":
        why(int(sys.argv[2]) if len(sys.argv) > 2 else 60, int(sys.argv[3]) if len(sys.argv) > 3 else 12)
    elif what == "cmd":
        print(json.dumps(ask(sys.argv[2], 60), indent=1, ensure_ascii=False))
    elif what == "all-menus":
        want = re.compile(sys.argv[3] if len(sys.argv) > 3 else ".")
        items = [(m["path"], m["path"]) for m in ask("menus", 60)
                 if m["enabled"] and not m["menu"] and not SKIP.search(m["path"]) and want.search(m["path"])]
        sys.exit(0 if run_all("trigger", items, sys.argv[2]) else 1)
    elif what == "all-buttons":
        want = re.compile(sys.argv[3] if len(sys.argv) > 3 else ".")
        # A button's number changes as windows come and go: find it again by what it is.
        def key(b):
            return (b["in"], b["name"], b["action"] or b["tip"] or b["text"])
        def label(b):
            return " / ".join(x for x in (b["action"], b["tip"], b["text"], b["in"].split(" < ")[0]) if x)[:90]
        seen, n, results = set(), 0, []
        os.makedirs(sys.argv[2], exist_ok=True)
        todo = [b for b in ask("buttons") if want.search(label(b) + b["in"])]
        for b in todo:
            now = [x for x in ask("buttons") or [] if key(x) == key(b)]
            if key(b) in seen or not now:
                continue
            seen.add(key(b))
            if not now[0]["enabled"]:
                print(f"  - {label(b)}  (off)")
                continue
            if SKIP_BUTTONS.search(label(b)):
                print(f"  - {label(b)}  (skipped)")
                continue
            r = step("press", now[0]["n"], sys.argv[2], n, 1.5)
            r["label"] = label(b)
            results.append(r)
            w = "; ".join(f"{x['class'].split('::')[-1]} '{x['title']}' {x['controls'][:14]}" + ("" if x["onscreen"] else " OFF SCREEN")
                          for x in (r["windows"] or []))
            flags = " ".join(k.upper() for k in ("died", "hung", "left") if r.get(k)) + (" CRASH/ASSERT " + r["crash"][0][:160] if r["crash"] else "")
            print(f"{n:3} {label(b)}  ->  {r['reply']}  {w}  {flags}", flush=True)
            n += 1
            with open(f"{sys.argv[2]}/results.json", "w") as f:
                json.dump(results, f, indent=1)
            if r.get("died") or r.get("hung"):
                sys.exit("stopping: Quarry has to be started again")
    else:
        print(__doc__)


if __name__ == "__main__":
    main()
