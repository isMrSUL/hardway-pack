# 2. Building it

You can build each half on its own. If you only change the plugin, use the `hardway.cak` of the release, and the other
way round.

## What you need

| For | Program |
|---|---|
| Plugin | **Visual Studio 2022** or its free Build Tools, with "Desktop development with C++". This includes the compiler, CMake, Ninja and a Windows SDK. |
| Both | **Windows SDK 10.0.26100.0**. It has `dxc`, Microsoft's shader compiler. Other versions may work; with this one the shaders come out byte for byte as in v1.0. |
| Shaders, tests | **Python 3.10 or newer**. No extra packages. |
| hardway.cak | Your own copy of **WWE 2K26**, and **CakeView** (by PWMods) to unpack and pack `.cak` files. |
| Playing | **CakeHook** (by PWMods), which loads `.asi` and `.cak` mods. |

## A. The plugin

1. Open the **x64 Native Tools Command Prompt for VS 2022** from the Start menu and go to the `plugin` folder.
2. For the F4 menu, get Dear ImGui: see [third_party/README.md](../plugin/third_party/README.md). Then:

   ```
   cmake --preset release
   cmake --build --preset release
   ```

   Without the menu, nothing has to be downloaded:

   ```
   cmake --preset release-nomenu
   cmake --build --preset release-nomenu
   ```

3. The result is `plugin/build/release/hardway.asi` (or `release-nomenu`).

CMake first turns each shader in `plugin/shaders` into a byte array, so the finished plugin is a single file.

## B. hardway.cak

The game's files are not in this repository, so you take them from your own game. The commands only read the game folder.

1. **Copy the shader packs out of the game.** Make a folder `game` in this repository, with a folder for each archive in
   it. Open the archive in CakeView, find the folder `YukesShaders`, and export it:

   | Open in CakeView | Export `YukesShaders` to |
   |---|---|
   | `bakedfile01.cak` | `game\bakedfile01` |
   | `bakedfile03.cak` | `game\bakedfile03` (newer versions of some packs) |

   Keep the two apart, or the files overwrite each other. The next step finds the right version by itself.

   *Prefer the command line? `cak/get_game_shaders.py` does this step in seconds. It needs
   [Bakery](https://github.com/Nenkai/Bakery) by Nenkai instead of CakeView.*

2. **Put the mod's code in.** In the `cak` folder:

   ```
   python build_shaders.py ..\game ..\out\hardway
   ```

   At the end you want to read `All changed shaders are byte for byte those of the v1.0 release.` If it says that they
   are not, but there was no error, the result is still valid. The plugin then needs the new list from step 5.
   If a pack is "from another version of the game", see [When the game is updated](03-game-shaders.md#when-the-game-is-updated).

3. **Add the five blood and sweat textures.** Open the release `hardway.cak` in CakeView and export its `Characters`
   folder into `out\hardway`. If you see a file `_textures.tdb`, export it too.

   You can leave them out, or make your own. Then blood stains and sweat look more like the unmodified game's.

4. **Pack it with CakeView.** Move `out\hardway\hardway_shaders.txt` somewhere else first: it belongs to the plugin, not
   into the archive. Then bake the folder in CakeView's window, or with:

   ```
   CakeView.exe "C:/path/to/out/hardway" "hardway" 3 0x99
   ```

   `0x99` stands for WWE 2K26. With its standard settings, CakeView writes `hardway.cak` straight into the game's
   `mods` folder. **Choose the name now:** the name is part of the encryption, so a .cak cannot be renamed later.

5. **Give the plugin the new list.** Put `hardway_shaders.txt` next to `hardway.asi`.

## C. Install

Close the game first.

```
WWE 2K26\mods\hardway.cak
WWE 2K26\Plugins\hardway.asi
WWE 2K26\Plugins\hardway.ini             from release/Plugins
WWE 2K26\Plugins\hardway_shaders.txt     from release/Plugins, or your own from step B.2
```

Start a match, then open `Plugins\hardway.log`. Good signs:

```
B2: ... shader fingerprints loaded               the list was found
B3a: hooked. Every call passes through us...     the plugin is between the game and Direct3D
B5: gravity + position maps + gear hash ready    the shaders have somewhere to write
B3: FIRST real-age pass submitted over ...       blood is being simulated
```

## Testing without the game

`tests/test_game.cpp` is a tiny program that does what the game does: it makes blood textures, paints wounds, draws a
"wrestler", clothes and a mat. It controls the clock that the plugin sees, so two runs do the same thing.

```
cd tests
cl /nologo /EHsc /std:c++17 /O2 test_game.cpp /link d3d12.lib dxgi.lib dxguid.lib user32.lib
python run_tests.py --plugin ..\plugin\build\release-nomenu\hardway.asi --game test_game.exe --out ..\out\test
```

Useful additions:

| Option | Effect |
|---|---|
| `--other old.asi` | Runs a second plugin with the same input and compares all results. Do this before and after you tidy up code. |
| `--set Pass.Drops=1` | Changes a setting. May be repeated. |
| `-- --debug` | Prints the errors that Direct3D's own checker finds. Needs the Windows feature "Graphics Tools". |
| `-- --record` | Also records blood pictures, like F6 in the game. |

Run one test at a time: a second copy of the plugin on the same PC stays idle on purpose.
Small differences are normal while the streams are on, because the graphics card does not always work in the same
order. Compare a plugin with itself first, to see how large they are.

Next: [The game's shaders](03-game-shaders.md)
