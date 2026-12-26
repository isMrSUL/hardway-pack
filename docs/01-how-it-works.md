# 1. How the mod works

## A few words first

| Word | Meaning |
|---|---|
| **Texture** | A picture in the graphics card's memory. It does not have to be a colour picture: it can hold any numbers. |
| **Texel** | One pixel of a texture. |
| **Shader** | A small program that runs on the graphics card. A *vertex shader* places the corners of a model, a *pixel shader* gives each pixel its colour, a *compute shader* just calculates. |
| **Direct3D 12 (D3D12)** | The Windows interface through which the game talks to the graphics card. |
| **Command list, queue** | The game writes its drawing orders into *command lists* and hands them to a *queue*. The card works through them later. |
| **Descriptor** | A small note that tells a shader where a texture or buffer is. Descriptors live in a *heap*. |
| **UV map** | How a flat texture is wrapped around a body. Skin is "unfolded" like a paper model. |

## Two halves

The game paints blood into a texture for each wrestler: one for the head, one for the body. Its skin shader reads that
texture and draws the blood. The mod changes both ends:

```
            the game paints a wound into the blood texture
                               |
   hardway.asi (the plugin)    v
   ten times a second:  age it, let it run, drip, dry, bleed again
                               |
                               v          the plugin writes its result back into the same texture
   hardway.cak (changed game shaders)
   every frame:  draw streams, wet and dry blood, sweat, stained clothes, dirty mat
                 ...and measure for the plugin which way is DOWN on each bit of skin
```

- **`hardway.asi`** is an ordinary Windows DLL with another extension. CakeHook loads it into the game. Source: `plugin/`.
- **`hardway.cak`** is an archive in the game's own format. CakeHook makes the game prefer the files in it over the
  original ones. It holds eight packs of changed shaders and five textures. Source: `cak/`.

They need each other: the plugin has no way to draw skin, and the skin shaders do not know how blood moves.

## Getting between the game and Direct3D

*Files: `hooks.cpp`, `dllmain.cpp`*

Each Direct3D object starts with a pointer to a table of functions, and all objects of a kind share one table. The
plugin makes a device, a command list and a queue of its own, finds the tables through them, and replaces some entries
with its own functions. From then on the game's calls arrive at the plugin first. Each hook looks at the call, may
change something, and passes it on.

```cpp
Hook(device, DeviceSlot::CreateCommittedResource, Hook_CreateCommittedResource, &Orig_CreateCommittedResource, "...");
```

## Finding the blood

*Files: `watcher.cpp`, `textures.cpp`*

Nobody tells the plugin which of the game's thousands of textures is blood. It uses two tricks:

- **By shape.** The game makes 512x512 (head) and 1024x512 (body) textures of one special kind when a match begins.
  A head and a body that appear together are one wrestler. A pause of five seconds before new ones means a new match.
- **By fingerprint.** Each compiled shader carries a 16-byte checksum of itself. `hardway_shaders.txt` lists the checksums
  of the shaders the mod cares about. So whenever the game switches shaders, the plugin knows what is about to be
  drawn: a head, a body, clothes, the ring mat, or new blood.

**HiRes** (`hires.cpp`): when the game asks for a blood texture, the plugin makes it twice as wide and high. The game does
not know, so when it paints into one, the plugin enlarges the drawing area by the same factor.

## One tick of blood

*Files: `blood_pass.cpp`, `blood_pass.hlsl`, `film.hlsl`*

Every 100 ms, after the game has handed in its work, `UpdateBlood` does this for each blood texture:

1. **Age** (`psA`). Is there more blood on a texel than last time? Then the game has just bled there: it is fresh. All
   other blood gets a little drier. A small peak of blood that stands out from its surroundings is marked as a *cut*.
2. **Drips** (`psF`). A drip is one texel that walks down the skin and leaves a stain. Each texel can work out by itself
   where its neighbours' drips are going, so drips are handed over without being lost or doubled.
3. **Streams** (`film.hlsl`). This is a small liquid simulation. Blood is a height map: how thick is the liquid here?
   Gravity pulls it down, surface tension holds it together, and the two together make thin streams with a round
   front. Cuts feed it: strongly when they are new, later in pulses of 2.5 seconds every 18 to 32 seconds.
4. **Pack** (`psB`). The result goes into the red, green and blue of the game's texture. The game keeps the amount of
   blood in alpha, and the plugin leaves that alone.

| Channel | Content after the plugin's pass |
|---|---|
| Red | half strength where there is a cut |
| Green | streams and drips |
| Blue | 0.5 to 1 = dry to fresh. The skin shader sees "0.45 or more" and knows that the plugin is running |
| Alpha | the game's own blood |

The texel in the top left corner carries a message for the skin shader: blue = 42 means "from the plugin", and green is
the number of this wrestler's gravity map.

## Which way is down?

*Files: `gravity.cpp`, and the patches for `yCh_skin` and `yCh_head`*

This is the heart of the mod. A blood texture is flat, unfolded skin, and wrestlers lie, hang and flip. "Down" is a
different direction at each texel, and it changes all the time. The plugin cannot know it, because it never sees the
wrestler's pose.

But the *skin shader* knows. While it draws a pixel, it has the position on the texture and the directions in which the
texture runs across the body. So the changed skin shader also writes a note: "at this spot of the texture, down is
this way." The notes land in a 256x128 **gravity map**, and the plugin reads it in the next tick.

For that, the shader needs somewhere to write. The plugin puts 129 descriptors at the very end of the game's own
descriptor heap. Just before the game draws skin, clothes or the mat, it points one of the game's root parameters
there, and puts the old value back right after the draw.

## Blood between bodies and clothes: the gear hash

*Files: `gravity.cpp`, `gear_hash.hlsl`, the patch for `yCh_gear`*

Clothes have no blood texture. The mod uses a **hash table by position** instead: a 34 MB buffer in which blood is filed
under its place in the world. A skin pixel with blood writes "blood at this spot". A clothes pixel looks up the spots
around it, and if there is blood, it stains itself. The same buffer also:

- carries a clock (+1 per tick) for the sweat and for the mat, which gets dirty over five minutes;
- carries a match counter, so that stains from the last match no longer count;
- is meant to let a stream run from the head to the body, two different textures (`csSeam`, `csNeck`). See below.

The layout is in [The game's shaders](03-game-shaders.md#the-gear-hash).

## Two unfinished features

The plugin also has **position maps**: like the gravity maps, but with the place in the world of each bit of skin. The
idea is that the skin shaders fill them. The shaders in the released `hardway.cak` do not do that yet, so the maps stay
empty, and the two features that read them have no effect in v1.0:

- **streams that cross from the head to the body** (`csSeam`, `csNeck` in `film.hlsl`);
- **falling drops** (`[Pass] Drops=1`). These also need the camera, which a shader should write into position map 0.

The plugin's half of both is here and works in the stand-in game, whose test shaders do fill the maps. The missing half
is a small addition to the skin patches: a good first project, see
[Make a mod like this with your own AI](05-make-your-own-with-ai.md#ideas-for-a-first-change).

### How falling drops would work

*Files: `drops.cpp`, `scene_depth.cpp`, `drops.hlsl`*

When a drip lets go of the skin, a drop starts there and falls. It is drawn over the finished picture, right before
`Present`. To hide drops behind objects, the plugin finds the depth buffer of the main view and keeps a copy.

## Rules the plugin lives by

- **Leave no traces.** Textures go back to the state they were found in, and changed settings are put back.
- **Recognise your own calls.** The plugin's own Direct3D calls also go through the hooks. `OurOwnCalls` marks them.
- **Never wait.** If the card is still busy with an older tick, this one is skipped.
- **Say what happens.** `hardway.log` tells what was found, how often each part ran, and what was refused.

Labels in the log: **B2** watching, **B3** blood textures and the blood pass, **B4a** capture, **B5** gravity, **B6** falling
drops, **B7** clothes and new matches.

Next: [Building it](02-building.md)
