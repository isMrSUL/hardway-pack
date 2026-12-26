"""Runs the plugin in the stand-in game (test_game.cpp) and compares two builds of it.

    python run_tests.py --plugin A.asi [--other B.asi] --game test_game.exe --out <folder> [--set Pass.Drops=1 ...]
                        [--dxc dxc.exe] [-- options for test_game.exe]

With --other, both builds get exactly the same input and their results are compared: textures, buffers, the
picture on the screen, and the log.
"""
import argparse, difflib, os, re, shutil, struct, subprocess, sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
SHADERS = {  # function: (profile, line in hardway_shaders.txt after the checksum)
    "vsFull": ("vs_6_0", None), "psPaint": ("ps_6_0", "liquid 00_ps 1 1"), "csSim": ("cs_6_0", "liquid 01_cs 1 1"),
    "psSkin": ("ps_6_0", "head 02_ps 4 19 grav"), "psCamera": ("ps_6_0", "body 02_ps 4 15 grav"),
    "psGear": ("ps_6_0", "gear 05_ps 4 15 grav"), "psMat": ("ps_6_0", "mat 0_ps 4 15 grav"),
    "psProbe": ("ps_6_0", None), "csDumpHash": ("cs_6_0", None),
}


def find_dxc():
    found = sorted(Path("C:/Program Files (x86)/Windows Kits/10/bin").glob("10.*/x64/dxc.exe"))
    return str(found[-1]) if found else "dxc"


def compile_shaders(dxc, folder):
    folder.mkdir(parents=True, exist_ok=True)
    lines = ["# digest  head|body  shader"]
    for name, (profile, entry) in SHADERS.items():
        out = folder / f"{name}.dxil"
        subprocess.run([dxc, "-nologo", "-T", profile, "-E", name, "-Fo", str(out), str(HERE / "test_game.hlsl")], check=True)
        if entry:
            lines.append(out.read_bytes()[4:20].hex() + " " + entry)
    return "\n".join(lines) + "\n"


def write_ini(source, target, changes):
    text = source.read_text(encoding="utf-8", errors="replace")
    for change in changes:
        key, value = change.split("=")
        section, key = key.split(".")
        pattern = re.compile(rf"(\[{section}\][^\[]*?^{key}=)[^\r\n]*", re.S | re.M)
        text, n = pattern.subn(rf"\g<1>{value}", text)
        if n != 1:
            sys.exit(f"no setting {section}.{key}")
    target.write_text(text)


def run(label, plugin, args, fingerprints):
    folder = args.out / label
    shutil.rmtree(folder, ignore_errors=True)
    (folder / "Plugins").mkdir(parents=True)
    (folder / "results").mkdir()
    (folder / "appdata").mkdir()
    shutil.copy(plugin, folder / "Plugins" / "hardway.asi")
    (folder / "Plugins" / "hardway_shaders.txt").write_text(fingerprints)
    write_ini(args.ini, folder / "Plugins" / "hardway.ini", args.set)
    env = dict(os.environ, LOCALAPPDATA=str(folder / "appdata"))      # keeps real crash dumps out of it
    p = subprocess.run([str(args.game.resolve()), str(folder / "Plugins"), str(args.out / "shaders"), str(folder / "results"), *args.options],
                       capture_output=True, text=True, timeout=300, env=env)
    text = p.stdout.strip()
    if p.returncode or not text.endswith("OK"):
        sys.exit(f"[{label}] the test game failed:\n{text}\n{p.stderr}")
    return text


def order(text):
    return re.search(r"order in memory:(.*)", text)[1].strip()


def compare_raw(a, b):
    """Largest and average difference, in steps of the texture's format."""
    x, y = a.read_bytes(), b.read_bytes()
    if x == y:
        return "identical", True
    if len(x) != len(y):
        return "different SIZE", False
    if a.name.startswith(("gear_hash", "seen")):
        n = sum(p != q for p, q in zip(struct.unpack(f"<{len(x)//4}I", x), struct.unpack(f"<{len(y)//4}I", y)))
        return f"{n} of {len(x)//4} numbers differ", False
    d = []
    for at in range(0, len(x), 4096):       # most blocks are equal; only look closely at the others
        if x[at:at + 4096] != y[at:at + 4096]:
            d += [abs(p - q) for p, q in zip(x[at:at + 4096], y[at:at + 4096]) if p != q]
    return f"{len(d)} of {len(x)} bytes differ, largest {max(d)}, more than 8 apart: {sum(v > 8 for v in d)}", False


def clean_log(path):
    lines = []
    for line in path.read_text(encoding="utf-8", errors="replace").splitlines():
        line = re.sub(r"^\[?\d+[-:]\d+[-:.\d ]*\]?\s*", "", line)
        line = re.sub(r"\b(0x)?[0-9A-Fa-f]{16}\b", "<address>", line)
        line = re.sub(r"[A-Za-z]:\\[^\s]*", "<path>", line)
        line = re.sub(r"pid \d+", "pid", line)
        lines.append(line)
    return lines


def main():
    options = sys.argv[1:]
    extra = []
    if "--" in options:
        at = options.index("--")
        options, extra = options[:at], options[at + 1:]
    ap = argparse.ArgumentParser()
    ap.add_argument("--plugin", type=Path, required=True)
    ap.add_argument("--other", type=Path)
    ap.add_argument("--game", type=Path, required=True)
    ap.add_argument("--out", type=Path, required=True)
    ap.add_argument("--ini", type=Path, default=HERE.parent / "release" / "Plugins" / "hardway.ini")
    ap.add_argument("--set", action="append", default=[], metavar="Section.Key=value")
    ap.add_argument("--dxc", default=find_dxc())
    args = ap.parse_args(options)
    args.options = extra
    args.out = args.out.resolve()

    fingerprints = compile_shaders(args.dxc, args.out / "shaders")
    text = run("a", args.plugin, args, fingerprints)
    print("[a]", text.replace("\n", "\n    "))
    if not args.other:
        return
    # The plugin handles the blood textures in the order of their addresses, and blood may run from one
    # to the next. Windows places them differently each time, so repeat until the order is the same.
    for attempt in range(20):
        other = run("b", args.other, args, fingerprints)
        if order(other) == order(text):
            break
    else:
        print("NOTE: the textures never came in the same order; expect more differences")
    print(f"[b] (attempt {attempt + 1})", other.replace("\n", "\n    "))

    a, b = args.out / "a", args.out / "b"
    names = sorted({p.name for d in (a, b) for p in (d / "results").iterdir()})
    for name in names:
        if not all((d / "results" / name).exists() for d in (a, b)):
            print(f"  {name:34} only in one of them")
            continue
        print(f"  {name:34} {compare_raw(a / 'results' / name, b / 'results' / name)[0]}")
    for pattern in ("bloodviewer/*/*.bv", "captures/*.bmap"):
        fa, fb = ({p.name: p.read_bytes() for p in (d / "Plugins").glob(pattern)} for d in (a, b))
        if fa or fb:
            print(f"  {pattern}: {len(fa)} and {len(fb)} files, {sum(fa.get(k) == fb.get(k) for k in fa)} identical")
    la, lb = clean_log(a / "Plugins" / "hardway.log"), clean_log(b / "Plugins" / "hardway.log")
    diff = [l for l in difflib.unified_diff(la, lb, "a", "b", lineterm="", n=0) if not l.startswith(("@@", "---", "+++"))]
    print(f"  log: {len(la)} and {len(lb)} lines, {len(diff)} differing")
    for line in diff[:60]:
        print("    " + line[:230])


main()
