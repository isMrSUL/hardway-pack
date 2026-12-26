# Instructions for AI coding tools

The Hardway Pack is a graphics mod for WWE 2K26: a Direct3D 12 plugin (`plugin/`) and changes to the game's compiled
shaders (`cak/`). Start with `docs/01-how-it-works.md`; read `docs/03-game-shaders.md` before touching `cak/`.

## Rules

- Never add game files to the repository: no `.cak`, `.ysh`, `.dds`, and no shader text that came out of the game.
  Patches may contain only the mod's own code.
- The game folder is read-only for you. Write into a separate folder; the user installs the mod.
- This is for offline visual changes. Do not add anything that touches online play, saves, purchases or anti-cheat.
- Ask the user before you download anything.
- Say what you tested and what you did not. "It compiles" is not "it works", and the stand-in game is not the game.

## Build and test

From an "x64 Native Tools Command Prompt for VS 2022":

    cd plugin
    cmake --preset release-nomenu && cmake --build --preset release-nomenu

`release` instead of `release-nomenu` includes the F4 menu and needs Dear ImGui (see `plugin/third_party/README.md`).
Tests: see "Testing without the game" in `docs/02-building.md`. Run one plugin test at a time: a second copy of the
plugin on the same PC stays idle on purpose.

## Things that break easily

- **Structs shared with shaders.** `cbuffer` blocks in `plugin/shaders` must match the C++ structs field by field.
- **The gear hash layout** (table in `docs/03-game-shaders.md`) is shared by the plugin and the patched game shaders.
- **Resource states.** The plugin works on the game's textures. Leave each one in the state you found it in.
- **Put things back.** What is set on the game's command list for a draw must be restored after it.
- **Our own calls** also go through the hooks. Wrap them in `OurOwnCalls`.
- **Many threads.** The game records command lists on several threads at once.
- **Shader size.** A changed game shader must keep its old size in bytes; `dxil.py` takes care of it.
- **HiRes=2.** The patched skin shaders expect 2048x1024 body and 1024x1024 head blood textures.

## Style

Plain English comments that say why, short functions, no new libraries without a good reason. `/W4` without warnings.
