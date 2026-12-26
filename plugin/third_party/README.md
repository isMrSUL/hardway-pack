# Dear ImGui

The F4 menu needs **Dear ImGui 1.91.9b** (MIT license, by Omar Cornut). It is not included here.

1. Download the source of version 1.91.9b: <https://github.com/ocornut/imgui/releases/tag/v1.91.9b>
2. Unpack it so that this file exists: `plugin/third_party/imgui/imgui.cpp`

Or with git, from the root of the repository:

```
git clone --depth 1 --branch v1.91.9b https://github.com/ocornut/imgui plugin/third_party/imgui
```

Without it you can still build the plugin without the menu: `cmake --preset release-nomenu`.
All settings are then changed in `hardway.ini`.
