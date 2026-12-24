#!/usr/bin/env python3
"""Drive Quarry's interface on a device or emulator, through src/app/quarry_uitest.cpp.

    scripts/uitest.py menus                 list the menu bar's items
    scripts/uitest.py cmd "<command>"       send one command (see quarry_uitest.cpp)
    scripts/uitest.py all-menus OUT [REGEX] trigger every enabled item (whose path matches),
                                            record what opens, photograph it, close it again
    scripts/uitest.py all-buttons OUT [REGEX]  the same for the tool buttons on screen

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


def main():
    what = sys.argv[1] if len(sys.argv) > 1 else "help"
    if what == "menus":
        for m in ask("menus", 60) or []:
            print(("  " if m["enabled"] else "- ") + m["path"] + ("  >" if m["menu"] else "")
                  + (f"  [{m['shortcut']}]" if m["shortcut"] else "") + ("  (on)" if m["checked"] else ""))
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
