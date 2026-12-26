# What the license covers, and what it does not

The [MIT license](LICENSE) covers everything in this repository: the plugin, its shaders, the tools, the patches
and the documentation.

It does **not** cover:

- **WWE 2K26** and its files. The game's shaders and textures belong to their owners (2K, Visual Concepts and
  others). None of them are in this repository. The tools read them from *your* installed copy of the game and write
  the result to *your* disk. Do not upload unpacked game files.
- **A finished `hardway.cak`.** It contains changed copies of the game's shader packs, so it is not MIT licensed.
- **The five blood and sweat textures** inside the release `hardway.cak`. They are not in this repository.
- **[Dear ImGui](https://github.com/ocornut/imgui)** by Omar Cornut, used for the F4 menu. It has its own MIT license.
  It is not included; if you publish a `hardway.asi` with the menu, include Dear ImGui's license text too.

Tools used, each with its own terms: CakeHook and CakeView (PWMods), Bakery (by Nenkai, optional), Microsoft's Windows SDK (dxc).

This is a fan project. It is not made, supported or approved by 2K, Visual Concepts or WWE. All names and trademarks
belong to their owners.
