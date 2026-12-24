#!/usr/bin/env python3
"""Find the source code of every package in the Toolchain Set.

    scripts/collect-sources.py [--download DIR]

For each package in toolchain-set/set.lock this finds the Termux recipe (packages/<name>/) at
the commit that built that version, and reads from it the license, the home page, and the
address and SHA-256 of the upstream source. It writes toolchain-set/sources.lock, which
scripts/collect-licenses.py shows in the app, and which says where the source of the GPL and
LGPL programs in the APK is. --download fetches the sources under the GPL, LGPL and MPL,
checks them, and copies the recipes (build scripts and patches) beside them, to publish next to a
release.

Needs a clone of termux-packages (made in build/termux-packages if it's missing).
"""
import argparse, hashlib, json, os, re, shutil, subprocess, sys, urllib.request

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
REPO = f"{ROOT}/build/termux-packages"
LOCK = f"{ROOT}/toolchain-set/set.lock"
OUT = f"{ROOT}/toolchain-set/sources.lock"


def log(*a):
    print("[sources]", *a, flush=True)


def git(*a, check=True):
    r = subprocess.run(["git", "-C", REPO, *a], capture_output=True, text=True)
    if check and r.returncode:
        sys.exit(r.stderr)
    return r.stdout


def recipe(commit, path):
    return git("show", f"{commit}:{path}", check=False)


def evaluate(text):
    """The recipe's variables, as bash sees them (recipes compute versions and addresses)."""
    names = ["VERSION", "REVISION", "SRCURL", "SHA256", "LICENSE", "HOMEPAGE"]
    # Assignments at the top level only: functions aren't run.
    body = re.split(r"(?m)^termux_step_\w+\s*\(\)", text)[0]
    script = ("TERMUX_SCRIPTDIR=/none TERMUX_PREFIX=/data/data/com.termux/files/usr TERMUX_ARCH=aarch64\n"
              "termux_setup_x() { :; }\n" + body + "\n" +
              "\n".join(f'for v in "${{TERMUX_PKG_{n}[@]}}"; do printf "%s\\t%s\\n" {n} "$v"; done' for n in names))
    r = subprocess.run(["bash", "--norc", "-c", script], capture_output=True, text=True, cwd="/",
                       env={"PATH": "/usr/bin:/bin"})
    d = {n: [] for n in names}
    for line in r.stdout.splitlines():
        k, _, v = line.partition("\t")
        if k in d and v:
            d[k].append(v)
    return d


def parents(tip):
    """package or subpackage name -> directory under packages/"""
    out = {}
    for line in git("ls-tree", "-r", "--name-only", tip, "packages/").splitlines():
        p = line.split("/")
        if len(p) == 3 and p[2] == "build.sh":
            out[p[1]] = p[1]
        elif len(p) == 3 and p[2].endswith(".subpackage.sh"):
            out.setdefault(p[2][:-len(".subpackage.sh")], p[1])
    return out


def full_version(d):
    v = d["VERSION"][0] if d["VERSION"] else ""
    r = d["REVISION"][0] if d["REVISION"] else ""
    return v + (f"-{r}" if r and r != "0" else "")


def find(directory, version, tip):
    want = version
    for commit in git("log", "--format=%H", "-n", "60", tip, "--", f"packages/{directory}").split():
        d = evaluate(recipe(commit, f"packages/{directory}/build.sh"))
        if want in (full_version(d), full_version(d).removesuffix("-0")) or want.removesuffix("-0") == full_version(d):
            return commit, d
    return None, None


def fetch(url, path, sha):
    ok = lambda: not sha or sha == "SKIP_CHECKSUM" or hashlib.sha256(open(path, "rb").read()).hexdigest() == sha
    if os.path.exists(path) and ok():
        return
    # SourceForge's own pages refuse scripts; its download host doesn't.
    url = re.sub(r"^https://sourceforge\.net/projects/([^/]+)/files/(.*)$", r"https://downloads.sourceforge.net/\1/\2", url)
    log("fetching", url)
    for attempt in range(6):  # Savannah and SourceForge pick a mirror each time, not always a live one
        try:
            req = urllib.request.Request(url, headers={"User-Agent": "curl/8"})
            with urllib.request.urlopen(req, timeout=60) as r, open(path, "wb") as f:
                shutil.copyfileobj(r, f)
            break
        except OSError as e:
            log("  trying again:", e)
    else:
        sys.exit(f"can't fetch {url}")
    if not ok():
        sys.exit(f"wrong checksum: {url}")


def copyleft(info):
    return re.search(r"GPL|MPL", info["license"])


def download(out, dest):
    """The source of every package under the GPL, LGPL or MPL, with its recipe and patches."""
    shutil.rmtree(f"{dest}/recipes", ignore_errors=True)
    os.makedirs(f"{dest}/sources", exist_ok=True)
    readme = ["Source code of the GPL, LGPL and MPL programs in the Quarry APK's Toolchain Set.", "",
              "sources/   the upstream source of each package, as Termux built it",
              "recipes/   Termux's build scripts and patches for it (termux-packages at the commit named below)", "",
              "The binaries in the APK are Termux's packages (toolchain-set/set.lock in Quarry's repository) with",
              "Termux's install path replaced by Quarry's (scripts/build-toolchain-set.py).", ""]
    for name, info in out.items():
        if not copyleft(info):
            continue
        files = []
        for x in info["source"]:
            if x["url"].startswith("git+"):
                sys.exit(f"{name}: source is a git repository")
            f = f"{info['recipe']}-{os.path.basename(x['url'])}" if not os.path.basename(x["url"]).startswith(info["recipe"]) \
                else os.path.basename(x["url"])
            fetch(x["url"], f"{dest}/sources/{f}", x["sha256"])
            files.append(f)
        text = recipe(info["commit"], f"packages/{info['recipe']}/build.sh")
        m = re.search(r'(?s)"https://mirrors\.kernel\.org/gnu/(\w+)/.*?-patches/', text)
        if m:  # bash and readline: numbered patches, listed in the recipe with their checksums
            gnu, version = m[1], info["version"].split("-")[0]
            main, level = version.rsplit(".", 1)
            sums = dict(re.findall(r"PATCH_CHECKSUMS\[(\d+)\]=([0-9a-f]{64})", text))
            for n in range(1, int(level) + 1):
                f = f"{gnu}{main.replace('.', '')}-{n:03d}"
                fetch(f"https://mirrors.kernel.org/gnu/{gnu}/{gnu}-{main}-patches/{f}", f"{dest}/sources/{f}", sums.get(f"{n:03d}", ""))
                files.append(f)
        d = f"{dest}/recipes/{info['recipe']}"
        if not os.path.isdir(d):
            for line in git("ls-tree", "-r", "--name-only", info["commit"], f"packages/{info['recipe']}/").splitlines():
                t = f"{dest}/recipes/{line.removeprefix('packages/')}"
                os.makedirs(os.path.dirname(t), exist_ok=True)
                with open(t, "wb") as f:
                    f.write(subprocess.run(["git", "-C", REPO, "show", f"{info['commit']}:{line}"], capture_output=True, check=True).stdout)
        readme.append(f"{name} {info['version']} ({info['license']}): {', '.join(files)}; recipes/{info['recipe']} at {info['commit'][:12]}")
    with open(f"{dest}/README.txt", "w") as f:
        f.write("\n".join(readme) + "\n")


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--download", metavar="DIR", help="fetch the sources of the GPL, LGPL and MPL packages into DIR")
    args = ap.parse_args()
    if not os.path.isdir(REPO):
        subprocess.run(["git", "clone", "-q", "--filter=blob:none", "--no-checkout",
                        "https://github.com/termux/termux-packages.git", REPO], check=True)
    with open(LOCK) as f:
        lock = json.load(f)
    old = json.load(open(OUT)) if os.path.exists(OUT) else {}
    tip = "origin/HEAD"
    dirs = parents(tip)
    out, missing = {}, []
    for name, info in lock.items():
        if old.get(name, {}).get("version") == info["version"]:
            out[name] = old[name]
            continue
        directory = dirs.get(name) or dirs.get(name.removesuffix("-static"))
        if not directory:
            missing.append(f"{name}: no recipe")
            continue
        commit, d = find(directory, info["version"], tip)
        if not commit:
            missing.append(f"{name} {info['version']}: version not in {directory}'s history")
            continue
        urls = [u for u in d["SRCURL"]]
        out[name] = {"version": info["version"], "recipe": directory, "commit": commit,
                     "license": ", ".join(d["LICENSE"]), "homepage": (d["HOMEPAGE"] or [""])[0],
                     "source": [{"url": u, "sha256": s} for u, s in zip(urls, d["SHA256"] + [""] * len(urls))]}
        log(name, info["version"], out[name]["license"], commit[:10], *urls)
    with open(OUT, "w") as f:
        json.dump(out, f, indent=1)
        f.write("\n")
    for m in missing:
        log("MISSING", m)
    if missing:
        sys.exit(1)
    if args.download:
        download(out, args.download)


if __name__ == "__main__":
    main()
