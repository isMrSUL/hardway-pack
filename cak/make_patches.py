"""Compares changed .ysh packs with the game's own and writes down only the difference.

    python make_patches.py <game folder> <changed folder> [--out patches] [--fingerprints hardway_shaders.txt]

Both folders are unpacked .cak files (see docs/03-game-shaders.md). The result contains the mod's own code and the
places where it goes in, not the game's shaders; build_shaders.py puts the two together again.
"""
import argparse, difflib, json, re, sys, tempfile
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

import dxil


def defines(line):
    m = re.match(r"\s*([%!]\d+)( =|:)", line)
    return m and m[1]


def shape(line):
    """The line without its numbers: this is what we compare."""
    return dxil.NUMBER.sub(r"\1", line)


def sections(lines):
    start = next(i for i, l in enumerate(lines) if l.startswith("define void"))
    end = next(i for i in range(start, len(lines)) if lines[i] == "}")
    return [(0, start), (start, end + 1), (end + 1, len(lines))]


def compare(old, new):
    """-> [(first line, line after the last, [new lines])] with old values as %12 and new ones as %$1."""
    pairs, edits = [], []
    for (a, b), (c, d) in zip(sections(old), sections(new)):
        matcher = difflib.SequenceMatcher(None, [shape(l) for l in old[a:b]], [shape(l) for l in new[c:d]], autojunk=False)
        for kind, i, j, k, l in matcher.get_opcodes():
            if kind == "equal":
                pairs += [(a + i + n, c + k + n) for n in range(j - i)]
            else:
                edits.append((a + i, a + j, c + k, c + l))

    back = {}                                       # number in the new text -> number in the old text
    for i, k in pairs:
        if defines(new[k]):
            back[defines(new[k])] = defines(old[i])
    fresh = {}
    for line in new:                                # everything else is ours
        name = defines(line)
        if name and name not in back:
            fresh[name] = f"{name[0]}${len(fresh) + 1}"

    def translate(line):
        return dxil.NUMBER.sub(lambda m: back.get(m[0]) or fresh.get(m[0], m[0]), line)

    hunks = [(i, j, [translate(l) for l in new[k:l_]]) for i, j, k, l_ in edits]
    hunks += [(i, i + 1, [translate(new[k])]) for i, k in pairs if translate(new[k]) != old[i]]     # same line, other operand
    hunks.sort(key=lambda h: (h[0], h[1]))
    return hunks


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("game", type=Path)
    ap.add_argument("changed", type=Path)
    ap.add_argument("--out", type=Path, default=Path(__file__).parent / "patches")
    ap.add_argument("--fingerprints", type=Path, help="an existing hardway_shaders.txt, for the names of the shaders")
    ap.add_argument("--dxc", type=Path)
    args = ap.parse_args()
    dxc = dxil.Dxc(args.dxc)
    names = {}
    if args.fingerprints:
        for line in args.fingerprints.read_text().splitlines():
            if line.strip() and line[0] != "#":
                names.setdefault(line[:32], []).append(line[33:].strip())
    game = {p.name.lower(): p for p in args.game.rglob("*.ysh")}
    args.out.mkdir(parents=True, exist_ok=True)

    for changed in sorted(args.changed.rglob("*.ysh")):
        old_pack, new_pack = game[changed.name.lower()].read_bytes(), changed.read_bytes()
        old, new = dxil.find_shaders(old_pack), dxil.find_shaders(new_pack)
        if old != new:
            sys.exit(f"{changed.name}: the shaders are not at the same places; is this the same version of the game?")

        blocks, block_ids, shaders, prints = [], {}, [], []

        def work(n):
            at, size = old[n]
            a, b = old_pack[at:at + size], new_pack[at:at + size]
            with tempfile.TemporaryDirectory() as folder:
                return n, a, b, compare(*(dxil.lines_of(dxc.disassemble(x, Path(folder) / "x.dxil")) for x in (a, b)))

        todo = [n for n, (at, size) in enumerate(old) if old_pack[at:at + size] != new_pack[at:at + size]]
        with ThreadPoolExecutor(8) as pool:
            results = list(pool.map(work, todo))
        for n, a, b, hunks in results:
            entry = {"shader": n, "from": dxil.digest(a), "to": dxil.digest(b), "changes": []}
            for first, last, lines in hunks:
                # The same code goes into many shaders; only the game's values it uses have other numbers.
                # Those become <1>, <2>, ... and the block is stored once.
                uses = []

                def slot(m):
                    if m[0] not in uses:
                        uses.append(m[0])
                    return f"<{uses.index(m[0]) + 1}>"
                text = "\n".join(dxil.NUMBER.sub(slot, l) for l in lines)
                if text not in block_ids:
                    block_ids[text] = len(blocks)
                    blocks.append(text)
                entry["changes"].append([first, last, block_ids[text], " ".join(uses)])
            shaders.append(entry)
        if not shaders:
            print(f"{changed.stem}: nothing changed")
            continue
        for n, (at, size) in enumerate(new):
            for name in names.get(dxil.digest(new_pack[at:at + size]), []):
                if [n, name] not in prints:
                    prints.append([n, name])

        stem = changed.stem
        relative = changed.relative_to(args.changed).as_posix()
        with open(args.out / f"{stem}.ll", "w", newline="\n") as f:
            f.write(f"; The mod's own code in {stem}.ysh, as DXIL text. See docs/03-game-shaders.md for what it does.\n"
                    f"; <1> <2> ... = values of the game's shader (listed per shader in {stem}.json), %$1 = our own.\n")
            for i, text in enumerate(blocks):
                f.write(f"\n;;; block {i}\n{text}\n")
        with open(args.out / f"{stem}.json", "w", newline="\n") as f:
            f.write("{\n" + f'"pack": {json.dumps(relative)},\n"shaders_in_pack": {len(old)},\n"shaders": [\n')
            f.write(",\n".join(json.dumps(s) for s in shaders))
            f.write("\n],\n\"fingerprints\": [\n" + ",\n".join(json.dumps(p) for p in prints) + "\n]\n}\n")
        print(f"{stem}: {len(shaders)} changed shaders, {len(blocks)} different blocks")


main()
