# File formats

All numbers are little-endian. `u32` = 32-bit unsigned integer.

## hardway_shaders.txt

One shader per line: checksum, kind, name, two numbers, and `grav` if the shader uses the gravity table.

```
2c0828a36618ce1a56592d22b006e89d body 02_ps 4 15 grav
```

| Kind | Meaning |
|---|---|
| `head`, `body`, `gear` | wrestlers' heads, bodies and clothes |
| `mat` | shaders that can draw the ring mat |
| `liquid` | the game's own blood painting and simulation |

`02_ps` = shader number 2 of its pack, a pixel shader (`vs` vertex, `cs` compute). The plugin does not use the two
numbers. The checksum is bytes 4 to 19 of the compiled shader.

## .bv: blood viewer pictures

F6 in the game starts and stops a recording: one picture of each blood texture per second, in
`Plugins\bloodviewer\rec_<time>\w<wrestler>_<head|body>_<number>.bv`.

| Size | Content |
|---|---|
| u32 | `BLDV` |
| u32, u32 | width, height |
| u32 | wrestler |
| u32 | 1 = head, 0 = body |
| u32 | number of the picture |
| u32 | milliseconds since the recording began |

Then each row, from the top. Repeat until the row is full: u32 *skip*, u32 *run*, then *run* pixels of 4 bytes (R, G, B, A).
*Skip* counts empty pixels, which are those with green = 0 and alpha = 0.

```python
import struct
def read_bv(path):
    data = open(path, "rb").read()
    magic, width, height, wrestler, head, number, ms = struct.unpack_from("<4s6I", data)
    pixels, at = bytearray(width * height * 4), 28
    for y in range(height):
        x = 0
        while x < width:
            skip, run = struct.unpack_from("<2I", data, at)
            x += skip
            pixels[(y * width + x) * 4:(y * width + x + run) * 4] = data[at + 8:at + 8 + run * 4]
            at += 8 + run * 4
            x += run
    return width, height, bytes(pixels)
```

## .bmap: captured uploads

With `[Capture] Enabled=1`, the plugin saves the pictures that the game uploads into its working blood maps, in
`Plugins\captures`.

| Size | Content |
|---|---|
| 8 bytes | `BLDMAP01` |
| u32, u32 | width, height |
| u32, u32 | x, y: where in the map it was written |
| u32 | milliseconds since the plugin started watching |
| u32 | a number for the map (part of its memory address) |
| width x height x 4 | the pixels, R, G, B, A |

## .ysh and .cak

These are the game's formats. See [The game's shaders](03-game-shaders.md) for `.ysh`. For `.cak`, use Bakery or CakeView.
