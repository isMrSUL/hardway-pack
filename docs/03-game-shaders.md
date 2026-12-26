# 3. The game's shaders

This chapter is about `hardway.cak`: how to change graphics code when all you have is the compiled game.

## Where the shaders are

The game's `bakedfile*.cak` archives contain a folder `YukesShaders` with `.ysh` files. Each one is a *pack*: up to
184 compiled shaders in a row, plus tables that say where each one starts. The game has many versions of "the same"
shader (with and without sweat, for close-ups, for reflections, ...), so a change must go into many shaders.

| Pack | Draws | Changed |
|---|---|---|
| `etc/yLiquidMap` | the game's own painting of wounds into the blood textures | 2 of 22 |
| `model/yCh_skin` | bodies | 6 of 14 |
| `model/yCh_head` | heads | 6 of 14 |
| `model/yCh_gear` | clothes | 14 of 25 |
| `modelpbr/ypbr` | objects, among them the ring mat | 36 of 184 |
| `modelpbr/yillumination` | the same, other lighting | 48 of 180 |
| `modelpbr/twolayer` | the same, two materials in layers | 24 of 63 |
| `prerender/environmentBlood` | blood pools on the mat | 2 of 8 |

v1.0 also contained `modelpbr/ylightmapped`, but without any change, so it is not needed.

Each shader is a **DXBC container**: a header with a 16-byte checksum, then parts with four-letter names.

| Part | Content |
|---|---|
| `DXIL` | the program |
| `RTS0` | the *root signature*: which textures and buffers the shader may use |
| `PSV0`, `STAT`, `ISG1`, `OSG1`, `HASH` | descriptions and checksums |

## The method

There is no source code for these shaders. But DXIL has a text form, a kind of readable assembler, and Microsoft's own
tools translate in both directions:

```
 game's shader --dxc -dumpbin--> text --add our lines--> text --assemble--> new shader --sign--> done
```

`cak/dxil.py` does all of this. The steps that take care:

1. **Insert, do not rewrite.** The mod's code goes in as whole blocks at a few places. The rest stays as it was.
2. **Number everything again.** In DXIL text, values are called `%1`, `%2`, ... and must be in order. After an insert,
   all later numbers move up. (`renumber`)
3. **Bring back the root signature.** The assembler drops `RTS0`, so the old one is attached again.
4. **Keep the size.** The pack's tables contain positions. If a shader keeps its size, the tables stay right. Text form
   drops the variable names, so there is usually enough room for new code; what is left is filled with an empty `PRIV`
   part.
5. **Sign.** Direct3D refuses a shader with a wrong checksum. Microsoft's `dxil.dll` checks the shader and signs it.

New inputs are the hard part, because the root signature cannot grow. But the game uses one big root signature for many
shaders, and it has places that these shaders do not use. The mod declares its maps in one of them (`u0` to `u127` and
the gear hash `u128`, in `space1`), and the plugin points that place at its own descriptors for the length of the draw.
For clothes, a constant buffer (`b31`, `space99`) is borrowed in the same way.

## What was changed

Read the blocks yourself in `cak/patches/<pack>.ll`. In plain words:

### Painting wounds (`yLiquidMap`)
When the game stamps a wound, the edge of the stamp fades out, so that no square corners show. The stamp's texture is
also read at the level of detail that fits its size, instead of always the finest.

### Skin (`yCh_skin`, `yCh_head`)
- **Smooth reading.** The blood texture is read with a bicubic filter, written for 2048x1024 (body) and 1024x1024 (head).
  That is why `HiRes=2` belongs to this pack.
- **Blood colour.** Alpha (the game's blood) and green (streams) are combined. Blue says how fresh it is: from bright
  and shiny to dark and dull.
- **Thickness.** The shader compares neighbouring texels and tilts the surface, so streams catch the light.
- **Sweat.** The skin is divided into 24 lanes with four drops each. A clock moves them, and each leaves a trail. In each
  lane the shader picks the direction that points down right now, so sweat follows the wrestler's pose.
- **Notes for the plugin.** If the corner texel says that the plugin is there, the shader writes "down" into the gravity
  map and strong blood into the gear hash. (The plugin's position maps are not filled yet; see
  [Two unfinished features](01-how-it-works.md#two-unfinished-features).)

Two body and two head versions (without `grav` in `hardway_shaders.txt`) write no notes, and their sweat takes the time
from a counter of the game instead of the gear hash.

### Clothes (`yCh_gear`)
- **Vertex shader:** remembers where each corner of the clothes was when it was first seen in this match and passes that
  on. Stains are filed under *that* position, so they stay on the cloth when the wrestler moves.
- **Pixel shader:** looks for blood in the eight cells around it. If there is enough, it adds a stain to eight cells of
  the cloth. A stain grows while the contact lasts and stays until the next match. Then it colours the cloth, at
  most 20 % at a time. `BloodItId` tells one piece of clothing from another.

### Ring mat (`ypbr`, `yillumination`, `twolayer`)
These shaders draw many things. The added code works out the pixel's place in the world and only acts on level surfaces
at the height of the mat, inside the ring. There it mixes in dirt from several layers of noise and small dark spots.
The strength is *time since the match began* divided by five minutes.

### Blood pools (`environmentBlood`)
The simulation gets 0.45 times the time step, so pools spread more slowly and stay smaller. The pixel shader blends
between texels, gives the pool a soft edge, and makes thick blood darker.

## The gear hash

One buffer of 34 MB. All numbers are 32-bit; positions are in bytes.

| From | Content |
|---|---|
| `0x0` | clock, +1 per tick (100 ms) |
| `0x4` | match number |
| `0x8` | waste bin: shaders that must write *somewhere* write here |
| `0x10` | **blood in the world.** 524,288 entries of 16 bytes: key, `clock << 8 \| amount`, normal. Counts for 2 ticks |
| `0x800010` | **stains on clothes.** 1,048,576 entries of 8 bytes: key, `match << 8 \| amount` |
| `0x1000010` | **first position of each clothes vertex.** 1,048,576 entries of 16 bytes: match and key, x, y, z |
| `0x2000010` | **streams that cross from one texture to another** (not in use yet). 65,536 entries of 8 bytes |
| `0x2080010` | the clock when the match began |

A world key is made of the rounded position, 10 bits per axis: `x+512 | y+512 << 10 | z+512 << 20 | 0x40000000`. The
place in the table is `key * 0x9E3779B1`, of which the highest bits are used. If two spots collide, the newer wins.

## Making your own change

1. Get and unpack the packs: steps B.1 and B.2 of [Building it](02-building.md).
2. Find the shader. In a frame debugger like RenderDoc or PIX (offline only), or with the plugin: it logs the checksum of
   unknown shaders that draw into blood textures (`UNRECOGNISED pass`).
3. Turn it into text. From the `cak` folder, for shader number 2 of a pack:

   ```python
   import dxil
   from pathlib import Path
   pack = Path("../game/bakedfile03/YukesShaders/model/yCh_skin.ysh").read_bytes()
   at, size = dxil.find_shaders(pack)[2]
   print(dxil.Dxc().disassemble(pack[at:at + size], "temp.dxil"))
   ```

4. Find the value you want to change. Look for the outputs (`storeOutput`) and read backwards.
5. Write your idea as a tiny HLSL shader and compile it with `dxc -T ps_6_0 -E main`. Its text shows which lines you need.
   Copy them in, and connect them to the game's values.
6. `dxil.rebuild(dxc, text, old)` makes the new shader. Put it back at the same place in the pack.
7. When it works, `make_patches.py <game> <changed>` writes down only the difference. Publish that, never the pack.

**Start small.** Make a colour completely green first. If you see green in the game, everything between your keyboard
and the screen works, and you can begin with the real thing.

## When the game is updated

A patch fits exactly one version of a shader; `build_shaders.py` checks that before it changes anything. After an update:

1. Export the shader packs again (step B.1 of [Building it](02-building.md#b-hardwaycak)). Updates can bring new
   `bakedfile*.cak` archives: look for `YukesShaders` in those too. If only *some* packs changed, the others still work.
2. For a changed pack, compare the old and the new shader as text. Often only the numbers moved. The entries in
   `patches/<pack>.json` are `[first line, line after the last, block, the game's values it uses]`; correct lines, values
   and the `from` checksum.
3. If the game's code itself has changed, go through "Making your own change" with the old block as a template.
4. Give the plugin the new `hardway_shaders.txt`.

Until then, remove `hardway.cak`: old shaders in a new game can look wrong or crash it.

Next: [How it was made, step by step](04-how-it-was-made.md)
