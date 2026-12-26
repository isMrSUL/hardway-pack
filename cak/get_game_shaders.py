"""Copies the shader packs that the mod changes out of YOUR installed game.

    python get_game_shaders.py "<WWE 2K26 folder>" <output folder> --bakery <Bakery.CLI.exe>

This is a shortcut: you can also export the folder YukesShaders with CakeView (docs/02-building.md, step B.1).

The game folder is only read. Bakery (github.com/Nenkai/Bakery) opens the game's .cak archives. A pack can be in several
archives, because updates bring newer ones; all of them are copied, and build_shaders.py takes the right one.
The files belong to the game's makers: use them on your own PC, and never upload them.
"""
import argparse, json, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

HERE = Path(__file__).resolve().parent


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("game", type=Path)
    ap.add_argument("out", type=Path)
    ap.add_argument("--bakery", type=Path, required=True)
    args = ap.parse_args()
    packs = [json.loads(p.read_text())["pack"] for p in sorted((HERE / "patches").glob("*.json"))]
    archives = sorted(args.game.glob("bakedfile*.cak"))
    if not archives:
        sys.exit(f"no bakedfile*.cak in {args.game}")

    def work(job):
        archive, pack = job
        folder = (args.out / archive.stem).resolve()
        folder.mkdir(parents=True, exist_ok=True)
        subprocess.run([str(args.bakery.resolve()), "unpack-file", "-i", str(archive), "-f", pack, "-o", str(folder)],
                       capture_output=True, cwd=folder)
        return any(p.name.lower() == Path(pack).name.lower() for p in folder.rglob("*.ysh"))

    jobs = [(a, p) for a in archives for p in packs]
    with ThreadPoolExecutor(6) as pool:
        found = list(pool.map(work, jobs))
    missing = []
    for pack in packs:
        where = [a.stem for (a, p), ok in zip(jobs, found) if p == pack and ok]
        print(f"{pack}: {', '.join(where) or 'NOT FOUND'}")
        if not where:
            missing.append(pack)
    for folder in args.out.iterdir():                       # archives without any of the packs
        if folder.is_dir() and not any(folder.iterdir()):
            folder.rmdir()
    if missing:
        sys.exit("Some packs were not found. Is this the right folder, and does this Bakery know the game's version?")


if __name__ == "__main__":
    main()
