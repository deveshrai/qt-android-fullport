#!/usr/bin/env python3
"""Build QtIDE's Toolchain Set from pinned Termux packages, relocated to QtIDE's prefix.

    scripts/build-toolchain-set.py [--update-lock]

Reads toolchain-set/set.toml, resolves dependencies against the Termux package index,
writes/uses toolchain-set/set.lock (exact versions + sha256), downloads the .debs into
dist/downloads/debs, unpacks them into dist/toolchain-set/usr and rewrites Termux's prefix.

Relocation: QtIDE's prefix is shorter than Termux's, so in binary files each NUL-terminated
string that contains the old prefix is rewritten in place and padded with NULs (this covers
ELF RUNPATHs, compiled-in default paths and data files); text files are rewritten normally;
absolute symlinks are retargeted.
"""
import argparse, glob, hashlib, io, json, os, re, shutil, stat, struct, subprocess, sys, tarfile, tomllib
import urllib.request

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SET = os.path.join(ROOT, "toolchain-set", "set.toml")
LOCK = os.path.join(ROOT, "toolchain-set", "set.lock")
DEBS = os.path.join(ROOT, "dist", "downloads", "debs")
OUT = os.path.join(ROOT, "dist", "toolchain-set")


def log(*a):
    print("[toolchain-set]", *a, flush=True)


def fetch(url, dest=None):
    req = urllib.request.Request(url, headers={"User-Agent": "qtide-toolchain-set"})
    with urllib.request.urlopen(req, timeout=120) as r:
        data = r.read()
    if dest:
        with open(dest + ".part", "wb") as f:
            f.write(data)
        os.replace(dest + ".part", dest)
    return data


def parse_index(text):
    pkgs = {}
    for block in text.split("\n\n"):
        fields, key = {}, None
        for line in block.splitlines():
            if line.startswith((" ", "\t")) and key:
                fields[key] += "\n" + line.strip()
            elif ":" in line:
                key, _, val = line.partition(":")
                fields[key] = val.strip()
        if "Package" in fields:
            pkgs[fields["Package"]] = fields
    # Virtual packages (Provides:)
    provides = {}
    for name, f in pkgs.items():
        for p in f.get("Provides", "").split(","):
            p = p.split("(")[0].strip()
            if p:
                provides.setdefault(p, name)
    return pkgs, provides


def dep_names(field):
    out = []
    for alt in field.split(","):
        alt = alt.strip()
        if not alt:
            continue
        # Take the first alternative of "a | b"
        first = alt.split("|")[0].strip()
        out.append(re.sub(r"\s*\(.*\)", "", first).split(":")[0].strip())
    return out


def resolve(cfg, pkgs, provides):
    exclude = set(cfg["packages"]["exclude"])
    want, seen = list(cfg["packages"]["install"]), {}
    while want:
        name = want.pop()
        name = name if name in pkgs else provides.get(name, name)
        if name in seen or name in exclude:
            continue
        if name not in pkgs:
            sys.exit(f"package not in index: {name}")
        f = pkgs[name]
        seen[name] = {"version": f["Version"], "filename": f["Filename"], "sha256": f["SHA256"]}
        for field in ("Depends", "Pre-Depends"):
            want += dep_names(f.get(field, ""))
    return dict(sorted(seen.items()))


def unpack_deb(path, dest):
    """Extract data.tar.* from a .deb (ar archive) into dest."""
    with open(path, "rb") as f:
        data = f.read()
    assert data[:8] == b"!<arch>\n", path
    pos = 8
    while pos < len(data):
        name = data[pos:pos + 16].decode().strip().rstrip("/")
        size = int(data[pos + 48:pos + 58].decode().strip())
        body = data[pos + 60:pos + 60 + size]
        pos += 60 + size + (size & 1)
        if name.startswith("data.tar"):
            if name.endswith(".zst"):
                body = subprocess.run(["zstd", "-dc"], input=body, capture_output=True, check=True).stdout
                name = "data.tar"
            mode = {"data.tar.xz": "r:xz", "data.tar.gz": "r:gz", "data.tar": "r:"}[name]
            with tarfile.open(fileobj=io.BytesIO(body), mode=mode) as t:
                t.extractall(dest, filter="tar")
            return
    raise RuntimeError(f"no data.tar in {path}")


def rewrite_binary(buf, old, new):
    """Replace old->new inside every NUL-terminated string containing old; keep length."""
    assert len(new) <= len(old)
    out = bytearray(buf)
    i = out.find(old)
    count = 0
    while i != -1:
        start = out.rfind(b"\0", 0, i) + 1
        end = out.find(b"\0", i)
        end = len(out) if end == -1 else end
        s = bytes(out[start:end])
        if all(32 <= c < 127 or c in (9, 10, 13) for c in s):
            # A C string: shorten it in place and pad with NULs.
            r = s.replace(old, new)
            out[start:end] = r + b"\0" * (len(s) - len(r))
            count += 1
            i = out.find(old, start + len(r))
        else:
            # Not a C string (e.g. marshalled frozen Python modules in libpython, whose
            # strings are length-prefixed): keep the length, padding the shorter prefix
            # with extra '/' (".../files///usr/bin" is the same path).
            same = new + b"/" * (len(old) - len(new))
            out[i:i + len(old)] = same
            count += 1
            i = out.find(old, i + len(old))
    return bytes(out), count


def relocate(usr, pairs):
    stats = {"text": 0, "binary": 0, "links": 0}
    for dirpath, dirnames, filenames in os.walk(usr):
        for n in dirnames + filenames:
            p = os.path.join(dirpath, n)
            if os.path.islink(p):
                t = os.readlink(p)
                for old, new in pairs:
                    if t.startswith(old.decode()):
                        os.remove(p)
                        os.symlink(new.decode() + t[len(old):], p)
                        stats["links"] += 1
                        break
                continue
            if n not in filenames or not os.path.isfile(p):
                continue
            with open(p, "rb") as f:
                buf = f.read()
            if not any(old in buf for old, _ in pairs):
                continue
            is_text = b"\0" not in buf[:8192]
            # NUL padding is only safe where strings are NUL-terminated: ELF files and ar
            # archives of ELF objects. Other binary formats (the JDK's jimage, class files,
            # .pyc) store length-prefixed strings and would be corrupted; leave them alone.
            if not is_text and not buf.startswith((b"\x7fELF", b"!<arch>\n")):
                stats.setdefault("skipped", []).append(os.path.relpath(p, usr))
                continue
            for old, new in pairs:
                if old in buf:
                    if is_text:
                        buf = buf.replace(old, new)
                    else:
                        buf, _ = rewrite_binary(buf, old, new)
            mode = os.stat(p).st_mode
            os.chmod(p, mode | stat.S_IWUSR)
            with open(p, "wb") as f:
                f.write(buf)
            os.chmod(p, mode)
            stats["text" if is_text else "binary"] += 1
    return stats


# Devices with 16 KB memory pages load only files whose segments are aligned for them.
PAGE = 16384
NDK = os.environ.get("ANDROID_NDK_ROOT", os.path.expanduser("~/Library/Android/sdk/ndk/27.3.13750724"))


def rebuild_spawn(usr):
    """Termux's libandroid-spawn 0.3 is aligned for 4 KB pages only; ninja, cmake and java need it.
    The same source (termux/libandroid-spawn, from their recipe), linked for both."""
    src = os.path.join(ROOT, "termux", "libandroid-spawn")
    out = os.path.join(usr, "lib", "libandroid-spawn.so")
    cxx = glob.glob(f"{NDK}/toolchains/llvm/prebuilt/*/bin/aarch64-linux-android28-clang++")[0]
    subprocess.run([cxx, "-Os", "-fPIC", "-shared", f"-I{src}", f"{src}/posix_spawn.cpp", "-o", out,
                    f"-Wl,-z,max-page-size={PAGE}", f"-Wl,-rpath,{os.path.dirname(out).replace(usr, PREFIX)}",
                    "-Wl,--enable-new-dtags", "-s"], check=True)


def rebuild_ninja(usr):
    """Ninja with patches/ninja, from the source that sources.lock names for Termux's package."""
    with open(os.path.join(ROOT, "toolchain-set", "sources.lock")) as f:
        source = json.load(f)["ninja"]["source"][0]
    archive = os.path.join(ROOT, "dist", "downloads", "ninja-" + os.path.basename(source["url"]))
    if not os.path.exists(archive):
        fetch(source["url"], archive)
    with open(archive, "rb") as f:
        if hashlib.sha256(f.read()).hexdigest() != source["sha256"]:
            os.remove(archive)
            sys.exit("sha256 mismatch: ninja's source")
    work = os.path.join(ROOT, "build", "ninja-android")
    shutil.rmtree(work, ignore_errors=True)
    os.makedirs(work)
    subprocess.run(["tar", "xzf", archive, "--strip-components=1", "-C", work], check=True)
    for patch in sorted(glob.glob(os.path.join(ROOT, "patches", "ninja", "*.patch"))):
        with open(patch) as f:
            text = f.read().replace("@TERMUX_PREFIX@", PREFIX)
        subprocess.run(["patch", "-p1", "-s"], input=text, text=True, cwd=work, check=True)
    # As in its configure.py: everything but the tests and what's for Windows.
    skip = re.compile(r"(_test|_perftest|^test|win32|^browse|^getopt|minidump|^msvc|hash_collision_bench|\.in\.cc$)")
    sources = [s for s in sorted(glob.glob(f"{work}/src/*.cc")) if not skip.search(os.path.basename(s))]
    cxx = glob.glob(f"{NDK}/toolchains/llvm/prebuilt/*/bin/aarch64-linux-android28-clang++")[0]
    subprocess.run([cxx, "-std=c++17", "-O2", "-DNDEBUG", "-DUSE_PPOLL=1", "-fno-exceptions", "-fno-rtti",
                    f"-I{ROOT}/termux/libandroid-spawn", *sources, "-o", os.path.join(usr, "bin", "ninja"),
                    "-static-libstdc++", f"-L{usr}/lib", "-landroid-spawn", f"-Wl,-z,max-page-size={PAGE}",
                    f"-Wl,-rpath,{PREFIX}/lib", "-Wl,--enable-new-dtags", "-s"], check=True)


def unaligned(usr):
    """The programs and libraries that wouldn't load on a device with 16 KB pages."""
    bad = []
    for dirpath, _, filenames in os.walk(usr):
        for n in filenames:
            p = os.path.join(dirpath, n)
            if os.path.islink(p) or not os.path.isfile(p):
                continue
            with open(p, "rb") as f:
                head = f.read(64)
                if len(head) < 64 or head[:5] != b"\x7fELF\x02" or struct.unpack_from("<HH", head, 16)[0] not in (2, 3):
                    continue
                (off,), (size, count) = struct.unpack_from("<Q", head, 32), struct.unpack_from("<HH", head, 54)
                f.seek(off)
                table = f.read(size * count)
            if any(struct.unpack_from("<I", table, i * size)[0] == 1
                   and struct.unpack_from("<Q", table, i * size + 48)[0] < PAGE for i in range(count)):
                bad.append(os.path.relpath(p, usr))
    return bad


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--update-lock", action="store_true", help="re-resolve against the current index")
    ap.add_argument("--add", action="store_true",
                    help="add what set.toml newly asks for to the lock, and leave the rest at its version")
    args = ap.parse_args()
    with open(SET, "rb") as f:
        cfg = tomllib.load(f)
    repo = cfg["repo"]
    base = repo["url"].rstrip("/")

    global PREFIX
    PREFIX = cfg["prefix"]["to"]
    if args.update_lock or args.add or not os.path.exists(LOCK):
        log("resolving against", base)
        idx = fetch(f"{base}/dists/{repo['dist']}/{repo['component']}/binary-{repo['arch']}/Packages").decode()
        pkgs, provides = parse_index(idx)
        lock = resolve(cfg, pkgs, provides)
        if args.add and os.path.exists(LOCK):
            with open(LOCK) as f:
                lock = {**lock, **json.load(f)}
        with open(LOCK, "w") as f:
            json.dump(lock, f, indent=1)
            f.write("\n")
        log(f"locked {len(lock)} packages -> {os.path.relpath(LOCK, ROOT)}")
    with open(LOCK) as f:
        lock = json.load(f)

    os.makedirs(DEBS, exist_ok=True)
    for name, e in lock.items():
        dest = os.path.join(DEBS, os.path.basename(e["filename"]))
        if not os.path.exists(dest):
            log("download", name, e["version"])
            fetch(f"{base}/{e['filename']}", dest)
        with open(dest, "rb") as f:
            if hashlib.sha256(f.read()).hexdigest() != e["sha256"]:
                os.remove(dest)
                sys.exit(f"sha256 mismatch: {name}")

    shutil.rmtree(OUT, ignore_errors=True)
    stage = os.path.join(OUT, "_root")
    os.makedirs(stage)
    for name, e in lock.items():
        unpack_deb(os.path.join(DEBS, os.path.basename(e["filename"])), stage)
    src = os.path.join(stage, cfg["prefix"]["from"].lstrip("/"))
    os.rename(src, os.path.join(OUT, "usr"))
    shutil.rmtree(stage)

    pre = cfg["prefix"]
    pairs = [(pre["from"].encode(), pre["to"].encode()), (pre["home_from"].encode(), pre["home_to"].encode())]
    for old, new in pairs:
        assert len(new) <= len(old), (old, new)
    log("relocating", pre["from"], "->", pre["to"])
    st = relocate(os.path.join(OUT, "usr"), pairs)
    log("rewrote", st)
    rebuild_spawn(os.path.join(OUT, "usr"))
    rebuild_ninja(os.path.join(OUT, "usr"))
    if bad := unaligned(os.path.join(OUT, "usr")):
        sys.exit("not aligned for 16 KB pages: " + ", ".join(bad))

    with open(os.path.join(OUT, "MANIFEST.json"), "w") as f:
        json.dump({"prefix": pre["to"], "packages": {k: v["version"] for k, v in lock.items()}}, f, indent=1)
    log("done:", OUT)


if __name__ == "__main__":
    main()
