# The Hardway Pack

A blood, sweat and ring-dirt mod for **WWE 2K26**, by SUL. This is its full source code, with tutorials.

*"Bleeding hardway" = in wrestling, bleeding from a real hit.*

| | |
|---|---|
| **Blood** | Starts at the cut and runs down in thin streams, following real gravity. Cuts bleed again in pulses all match. Old blood dries into dark stains. Blood gets on clothes. |
| **Sweat** | Drops keep running down the skin, also on top of blood. |
| **Ring mat** | Clean at the bell, fully dirty after five minutes. Blood pools spread slowly. |
| **Menu** | Press F4 in the game to change the blood settings. |

## Just want to play?

You need the finished release (`hardway.asi`, `hardway.ini`, `hardway_shaders.txt`, `hardway.cak`) and
**CakeHook**, which loads mods into the game. Close the game, copy the release's `mods` and `Plugins` folders into your
WWE 2K26 folder, and start a match. Do not rename `hardway.cak`: a renamed .cak does not load.

To remove the mod, delete `mods\hardway.cak` and the `Plugins\hardway*` files.

## Want to learn how it works, or make your own?

Read these in order. No page assumes that you know Direct3D.

1. [How the mod works](docs/01-how-it-works.md): the two halves of the mod and what happens in each frame
2. [Building it](docs/02-building.md): from this repository to a working mod
3. [The game's shaders](docs/03-game-shaders.md): how the game's own graphics code was changed
4. [How it was made, step by step](docs/04-how-it-was-made.md): the road from "nothing" to v1.0
5. [Make a mod like this with your own AI](docs/05-make-your-own-with-ai.md): Codex, Claude Code or any other, with prompts

Also: [file formats](docs/file-formats.md) and [differences from v1.0](docs/changes-from-v1.md).

## What is in here

```
plugin/      hardway.asi: C++ and HLSL. Watches the game and simulates the blood.
cak/         Tools and patches that put the mod's code into the game's own shaders (hardway.cak).
tests/       A tiny stand-in game, to test the plugin without WWE 2K26.
release/     The settings file and the shader list that go next to the plugin.
docs/        The tutorials.
AGENTS.md    Instructions for AI coding tools that work on this repository.
```

## Where this source comes from

The original source of v1.0 was lost when a PC was formatted. This version was **rebuilt from the released files**:
decompiled, rewritten as readable code with an AI (Claude Code), and compared with the original. What was checked:

- **Game shaders:** applying the patches in `cak/patches` gives back all 138 changed shaders of the released
  `hardway.cak`, byte for byte.
- **Plugin:** the released and the rebuilt plugin were run side by side in the stand-in game, with several settings.
  Their results match, apart from the small random differences that the released plugin also shows against itself.
- **Not checked yet:** the rebuilt plugin has not been played in WWE 2K26, and the F4 menu's code has not been compiled.

Names, comments and file layout are new, because a compiled program does not contain them.

## License

[MIT](LICENSE): use it, change it, share it, also in your own mods. Keep the copyright notice.
The game's own files are not covered and not included; see [NOTICE.md](NOTICE.md).

Not affiliated with 2K, Visual Concepts or WWE.
