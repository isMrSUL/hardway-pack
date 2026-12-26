"""Puts the Hardway Pack's code into the game's own shader packs.

    python build_shaders.py <game folder> <output folder>

<game folder> is what you unpacked from YOUR copy of the game (see docs/03-game-shaders.md).
Writes the finished .ysh packs, ready to be baked into hardway.cak, and hardway_shaders.txt for the plugin.
"""
import argparse, json, re, sys, tempfile
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

import dxil

HERE = Path(__file__).resolve().parent


def load_blocks(path):
    text = path.read_text()
    return [b.split("\n", 1)[1].rstrip("\n").split("\n") if "\n" in b else [] for b in re.split(r"^;;; block ", text, flags=re.M)[1:]]


def apply(lines, changes, blocks):
    out, at = [], 0
    for first, last, block, uses in changes:
        uses = uses.split()
        out += lines[at:first]
        out += [re.sub(r"<(\d+)>", lambda m: uses[int(m[1]) - 1], l) for l in blocks[block] if l]
        at = max(at, last)
    return dxil.renumber(out + lines[at:])


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("game", type=Path)
    ap.add_argument("out", type=Path)
    ap.add_argument("--patches", type=Path, default=HERE / "patches")
    ap.add_argument("--dxc", type=Path, help="folder with dxc.exe, dxcompiler.dll and dxil.dll (default: newest Windows SDK)")
    args = ap.parse_args()
    dxc = dxil.Dxc(args.dxc)
    print("using", dxc.folder)
    game = {}
    for p in sorted(args.game.rglob("*.ysh")):
        game.setdefault(p.name.lower(), []).append(p)

    fingerprints = ["# digest  group  shader - written by build_shaders.py, read by the plugin"]
    other = 0
    for path in sorted(args.patches.glob("*.json")):
        patch = json.loads(path.read_text())
        blocks = load_blocks(path.with_suffix(".ll"))
        name = Path(patch["pack"]).name

        # Game updates bring newer versions of a pack in other .cak files: take the one the patch was made for.
        for candidate in game.get(name.lower(), []):
            data = bytearray(candidate.read_bytes())
            places = dxil.find_shaders(data)
            if len(places) == patch["shaders_in_pack"] and all(
                    dxil.digest(data[places[s["shader"]][0]:][:32]) == s["from"] for s in patch["shaders"]):
                break
        else:
            sys.exit(f"{name}: not found, or from another version of the game than these patches were made for.\n"
                     f"See 'When the game is updated' in docs/03-game-shaders.md.")

        def work(shader):
            at, size = places[shader["shader"]]
            old = bytes(data[at:at + size])
            with tempfile.TemporaryDirectory() as folder:
                lines = dxil.lines_of(dxc.disassemble(old, Path(folder) / "x.dxil"))
            return at, shader, dxil.rebuild(dxc, dxil.to_text(apply(lines, shader["changes"], blocks)), old)

        with ThreadPoolExecutor(8) as pool:
            for at, shader, new in pool.map(work, patch["shaders"]):
                data[at:at + len(new)] = new
                other += dxil.digest(new) != shader["to"]
        target = args.out / patch["pack"]
        target.parent.mkdir(parents=True, exist_ok=True)
        target.write_bytes(data)
        for number, label in patch["fingerprints"]:
            fingerprints.append(f"{dxil.digest(data[places[number][0]:][:32])} {label}")
        print(f"{patch['pack']}: {len(patch['shaders'])} shaders changed")

    (args.out / "hardway_shaders.txt").write_text("\n".join(fingerprints) + "\n")
    if other:
        print(f"{other} shader(s) are not byte for byte those of the v1.0 release. That is normal with another version of dxc,\n"
              "but the plugin then needs the new hardway_shaders.txt from the output folder.")
    else:
        print("All changed shaders are byte for byte those of the v1.0 release.")


if __name__ == "__main__":
    main()
