#!/usr/bin/env python3
"""Vendor pinned third-party sources into third_party/.

  python3 tools/vendor.py            download every pinned dependency and rewrite third_party/
  python3 tools/vendor.py NAME ...   refresh only the named dependencies
  python3 tools/vendor.py --check    verify the checked-in files against third_party/manifest.json

Sources are taken from immutable commits, never from branches or tags, and
only the files needed to build are kept. Vendored files are never edited: if a
change is ever needed it must be a documented patch, which --check would flag.
"""
import fnmatch, hashlib, io, json, os, shutil, sys, tarfile, urllib.request

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "third_party")
MANIFEST = os.path.join(ROOT, "manifest.json")

DEPS = {
    "pooria-language": {
        "repo": "xpoorib/pooria-language",
        "version": "0.1.0",
        "commit": "b52ee819d0db11346a1edef8ec707cb721896152",
        "license": "No root LICENSE file upstream (same owner as this repository) - see THIRD_PARTY_NOTICES.md",
        "keep": ["src/*.c", "src/*.h", "lib/*.pooria", "tools/embed.py"],
        "drop": ["src/stdlib_gen.c"],
    },
    "raylib": {
        "repo": "raysan5/raylib",
        "version": "6.2",
        "commit": "02566453880e06bec97f5b8160fa6fe1e98397ca",
        "license": "Zlib",
        "keep": ["LICENSE", "src/*.c", "src/*.h", "src/external/*.h", "src/external/*.c",
                 "src/external/glfw/*", "src/platforms/rcore_desktop_glfw.c",
                 "src/platforms/rcore_android.c", "src/platforms/rcore_web.c"],
        "drop": ["src/external/m3d.h.bak", "src/external/rlsw.h", "src/external/win32_clipboard.h.bak"],
    },
    "box2d": {
        "repo": "erincatto/box2d",
        "version": "3.2.0",
        "commit": "178495ba35695aefe9c321e569d2277f06db3b90",
        "license": "MIT",
        "keep": ["LICENSE", "src/*.c", "src/*.h", "src/*.inl", "include/*"],
        "drop": [],
    },
    "box3d": {
        "repo": "erincatto/box3d",
        "version": "0.1.0",
        "commit": "8441b4a06d6d09dcfb0b0f704df4d847d1437b92",
        "license": "MIT",
        "keep": ["LICENSE", "src/*.c", "src/*.h", "src/*.inl", "include/*"],
        "drop": [],
    },
    "enet": {
        "repo": "lsalzman/enet",
        "version": "1.3.18",
        "commit": "2662c0de09e36f2a2030ccc2c528a3e4c9e8138a",
        "license": "MIT",
        "keep": ["LICENSE", "*.c", "include/*"],
        "drop": [],
    },
}


def wanted(path, dep):
    hit = any(fnmatch.fnmatch(path, k) and (("/*" in k and k.endswith("/*")) or path.count("/") == k.count("/"))
              for k in dep["keep"])
    return hit and not any(fnmatch.fnmatch(path, d) for d in dep["drop"])


def fetch(name, dep):
    url = f"https://codeload.github.com/{dep['repo']}/tar.gz/{dep['commit']}"
    print(f"{name}: {url}")
    data = urllib.request.urlopen(url).read()
    dest = os.path.join(ROOT, name)
    shutil.rmtree(dest, ignore_errors=True)
    files = {}
    with tarfile.open(fileobj=io.BytesIO(data), mode="r:gz") as tar:
        for m in tar.getmembers():
            rel = m.name.split("/", 1)[1] if "/" in m.name else ""
            if not m.isfile() or not rel or ".." in rel.split("/") or not wanted(rel, dep):
                continue
            blob = tar.extractfile(m).read()
            out = os.path.join(dest, rel)
            os.makedirs(os.path.dirname(out), exist_ok=True)
            with open(out, "wb") as f:
                f.write(blob)
            files[rel] = hashlib.sha256(blob).hexdigest()
    if not files:
        sys.exit(f"{name}: no files matched")
    print(f"  {len(files)} files")
    return {"repo": f"https://github.com/{dep['repo']}", "version": dep["version"],
            "commit": dep["commit"], "license": dep["license"], "files": dict(sorted(files.items()))}


def check():
    man, bad = json.load(open(MANIFEST)), 0
    for name, dep in man.items():
        base = os.path.join(ROOT, name)
        seen = set()
        for d, _, fs in os.walk(base):
            seen.update(os.path.relpath(os.path.join(d, f), base).replace(os.sep, "/") for f in fs)
        for rel, want in dep["files"].items():
            p = os.path.join(base, rel)
            if not os.path.isfile(p):
                print(f"missing   {name}/{rel}"); bad += 1
            elif hashlib.sha256(open(p, "rb").read()).hexdigest() != want:
                print(f"modified  {name}/{rel}"); bad += 1
        for rel in sorted(seen - set(dep["files"])):
            print(f"unlisted  {name}/{rel}"); bad += 1
        print(f"{name} {dep['version']} @ {dep['commit'][:12]}: {len(dep['files'])} files")
    if bad:
        sys.exit(f"{bad} problem(s): third_party/ differs from the pinned upstream commits")
    print("third_party/ matches the pinned upstream commits")


def main():
    args = sys.argv[1:]
    if args == ["--check"]:
        return check()
    unknown = [a for a in args if a not in DEPS]
    if unknown:
        sys.exit(f"unknown dependency: {', '.join(unknown)} (known: {', '.join(DEPS)})")
    man = json.load(open(MANIFEST)) if os.path.exists(MANIFEST) else {}
    for name in args or DEPS:
        man[name] = fetch(name, DEPS[name])
    with open(MANIFEST, "w", newline="\n") as f:
        json.dump({k: man[k] for k in DEPS if k in man}, f, indent=1)
        f.write("\n")


if __name__ == "__main__":
    main()
