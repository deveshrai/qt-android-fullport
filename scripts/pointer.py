#!/usr/bin/env python3
"""A virtual mouse or touchpad for a device or emulator, through Android's `uinput` tool: unlike
`adb shell input` it has a right button, and events arrive exactly as from real hardware.

    scripts/pointer.py mouse|touchpad ACTION...

ACTION: to X Y (device pixels) | by DX DY (for drags, when the position isn't known) | left | right | middle | double | hold SECONDS | wheel STEPS
        press left|right | release | twofinger (tap with two fingers; touchpad)
        shot FILE (screenshot while the device stays plugged in)
ANDROID_SERIAL picks the device.
"""
import json, os, re, subprocess, sys, time

ADB = os.environ.get("ADB", os.path.expanduser("~/Library/Android/sdk/platform-tools/adb"))


def shell(cmd):
    return subprocess.run([ADB, "shell", cmd], capture_output=True).stdout.decode(errors="replace")


class Pointer:
    W, H = 1500, 1000  # touchpad units, 12 per mm

    def __init__(self, pad):
        self.pad, self.down, self.track = pad, None, 1
        self.p = subprocess.Popen([ADB, "shell", "uinput -"], stdin=subprocess.PIPE,
                                  stdout=subprocess.DEVNULL)
        c = [{"type": "UI_SET_EVBIT", "data": ["EV_KEY", "EV_ABS" if pad else "EV_REL"]}]
        d = {"id": 1, "command": "register", "vid": 0x18D1, "pid": 0x4F00 + pad, "bus": "usb",
             "name": "Quarry test " + ("touchpad" if pad else "mouse"), "configuration": c}
        if pad:
            c += [{"type": "UI_SET_KEYBIT", "data": ["BTN_LEFT", "BTN_TOUCH", "BTN_TOOL_FINGER", "BTN_TOOL_DOUBLETAP"]},
                  {"type": "UI_SET_ABSBIT", "data": ["ABS_X", "ABS_Y", "ABS_MT_SLOT", "ABS_MT_TRACKING_ID", "ABS_MT_POSITION_X",
                                                     "ABS_MT_POSITION_Y", "ABS_MT_PRESSURE", "ABS_MT_TOUCH_MAJOR"]},
                  {"type": "UI_SET_PROPBIT", "data": ["INPUT_PROP_POINTER", "INPUT_PROP_BUTTONPAD"]}]
            info = lambda n, hi, res=0: {"code": n, "info": {"value": 0, "minimum": 0, "maximum": hi, "fuzz": 0, "flat": 0, "resolution": res}}
            d["abs_info"] = [info("ABS_X", self.W, 12), info("ABS_Y", self.H, 12), info("ABS_MT_SLOT", 4), info("ABS_MT_TRACKING_ID", 65535),
                             info("ABS_MT_POSITION_X", self.W, 12), info("ABS_MT_POSITION_Y", self.H, 12), info("ABS_MT_PRESSURE", 255), info("ABS_MT_TOUCH_MAJOR", 255)]
        else:
            c += [{"type": "UI_SET_KEYBIT", "data": ["BTN_LEFT", "BTN_RIGHT", "BTN_MIDDLE"]},
                  {"type": "UI_SET_RELBIT", "data": ["REL_X", "REL_Y", "REL_WHEEL"]}]
        self.send(d)
        time.sleep(3)

    def send(self, d):
        self.p.stdin.write(json.dumps(d).encode() + b"\n")
        self.p.stdin.flush()

    def ev(self, *triples, wait=0.012):
        out = []
        for t, c, v in triples:
            out += [t, c, v]
        self.send({"id": 1, "command": "inject", "events": out + ["EV_SYN", "SYN_REPORT", 0]})
        time.sleep(wait)

    def fingers(self, pts, button=None, wait=0.012):
        """Touchpad: put these fingers down / move them there; [] lifts all."""
        e, old = [], self.down or 0
        for i, (x, y) in enumerate(pts):
            e.append(("EV_ABS", "ABS_MT_SLOT", i))
            if i >= old:
                e.append(("EV_ABS", "ABS_MT_TRACKING_ID", self.track)); self.track += 1
            e += [("EV_ABS", "ABS_MT_POSITION_X", int(x)), ("EV_ABS", "ABS_MT_POSITION_Y", int(y)),
                  ("EV_ABS", "ABS_MT_PRESSURE", 60), ("EV_ABS", "ABS_MT_TOUCH_MAJOR", 90)]
        for i in range(len(pts), old):
            e += [("EV_ABS", "ABS_MT_SLOT", i), ("EV_ABS", "ABS_MT_TRACKING_ID", -1)]
        n = len(pts)
        e += [("EV_KEY", "BTN_TOUCH", int(n > 0)), ("EV_KEY", "BTN_TOOL_FINGER", int(n == 1)), ("EV_KEY", "BTN_TOOL_DOUBLETAP", int(n == 2))]
        if pts:
            e += [("EV_ABS", "ABS_X", int(pts[0][0])), ("EV_ABS", "ABS_Y", int(pts[0][1]))]
        if button is not None:
            e.append(("EV_KEY", "BTN_LEFT", button))
        self.down = n
        self.ev(*e, wait=wait)

    def where(self):
        """The pointer in screen pixels, from the input service's own dump."""
        t = shell("dumpsys input")
        m = re.search(r"Pointer\(id=0, \w+\) at \(([-\d.]+), ([-\d.]+)\)", t[t.find("CursorStatesByDisplay"):])
        v = re.search(r"displayId=0, uniqueId[^\n]*?orientation=(\d)[^\n]*?logicalFrame=\[0, 0, (\d+), (\d+)\]", t)
        if not m or not v:
            return None
        # In the display's natural orientation: turn it with the screen.
        x, y, w, h = float(m[1]), float(m[2]), int(v[2]), int(v[3])
        return {"0": (x, y), "1": (y, h - x), "2": (w - x, h - y), "3": (w - y, x)}[v[1]]

    def move(self, dx, dy):
        n = max(1, int(max(abs(dx), abs(dy)) // 6))
        if self.pad:
            cx, cy = self.W / 2, self.H / 2
            lim = min(1, 350 / max(abs(dx), abs(dy), 1)); dx, dy = dx * lim, dy * lim
            n = max(4, int(max(abs(dx), abs(dy)) // 6))
            for i in range(n + 1):
                self.fingers([(cx + dx * i / n, cy + dy * i / n)])
            time.sleep(0.1)
            self.fingers([])
            time.sleep(0.3)
        else:
            px = py = 0
            for i in range(1, n + 1):
                x, y = round(dx * i / n), round(dy * i / n)
                self.ev(("EV_REL", "REL_X", x - px), ("EV_REL", "REL_Y", y - py)); px, py = x, y
            time.sleep(0.1)

    def click(self, b):
        self.press(b); time.sleep(0.08); self.release()

    def press(self, b):
        self.b = b
        if self.pad:
            c = (self.W / 2, self.H / 2)
            f = [c] if b == "left" else [c, (c[0] + 250, c[1])]
            self.fingers(f, wait=0.06); self.fingers(f, button=1, wait=0.03)
        else:
            self.ev(("EV_KEY", "BTN_" + b.upper(), 1))

    def release(self):
        if self.pad:
            c = (self.W / 2, self.H / 2)
            f = [c] if self.b == "left" else [c, (c[0] + 250, c[1])]
            self.fingers(f, button=0, wait=0.03); self.fingers([])
        else:
            self.ev(("EV_KEY", "BTN_" + self.b.upper(), 0))


def main():
    a = sys.argv[1:]
    p = Pointer(a.pop(0) == "touchpad")
    while a:
        c = a.pop(0)
        if c == "to":
            x, y = float(a.pop(0)), float(a.pop(0))
            p.move(5, 5); gain = 1.0
            for _ in range(40):
                w = p.where()
                if not w: sys.exit("no pointer position in dumpsys input")
                dx, dy = x - w[0], y - w[1]
                if abs(dx) < 4 and abs(dy) < 4: break
                p.move(dx * gain, dy * gain)
                w2 = p.where()
                done = ((w2[0] - w[0]) * dx + (w2[1] - w[1]) * dy) / (dx * dx + dy * dy)
                if done > 0.02: gain = max(0.1, min(5, gain / done)) if done < 3 else gain / 3
            print("at", p.where())
        elif c == "by": p.move(float(a.pop(0)), float(a.pop(0)))
        elif c in ("left", "right", "middle"): p.click(c)
        elif c == "double": p.click("left"); time.sleep(0.05); p.click("left")
        elif c == "press": p.press(a.pop(0))
        elif c == "release": p.release()
        elif c == "twofinger":
            m = (p.W / 2, p.H / 2); p.fingers([m, (m[0] + 250, m[1])], wait=0.06); p.fingers([])
        elif c == "hold": time.sleep(float(a.pop(0)))
        elif c == "wheel": p.ev(("EV_REL", "REL_WHEEL", int(a.pop(0))))
        elif c == "shot":
            open(a.pop(0), "wb").write(subprocess.run([ADB, "exec-out", "screencap", "-p"], capture_output=True).stdout)
        else: sys.exit("unknown action " + c)
        time.sleep(0.3)
    p.p.stdin.close(); p.p.wait(5)


main()
