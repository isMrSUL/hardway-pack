# 4. How it was made, step by step

This page is the road from an unmodified game to v1.0, in an order in which you could walk it yourself.

> The notes and early versions of the mod are lost. The steps are **reconstructed** from the finished files: the plugin's
> log messages still carry the labels of the stages (B2, B3a, B3b, ... B7), old tools are still inside it, and the changed
> shaders can be compared with the game's. The order within a stage, and everything that was tried and thrown away, is
> not known.

The idea behind each stage is the same: **look first, change one small thing, check it in the game, keep a log.**

## Stage 0: Get in, and do nothing

*Goal: a DLL in the game that only writes a log file.*

CakeHook loads every `.asi` in `Plugins`. Windows calls `DllMain`, which starts a thread; the thread writes a line into
`hardway.log`. It also makes sure that only one copy is active, and saves the game's crash dumps, because there will be
crashes.

**Done when** the log has a line and the game runs as before. *Code: `dllmain.cpp`, `log.cpp`.*

## Stage B2: Watch

*Goal: know what the game does, without changing it.*

First the plugin made a Direct3D device of its own and wrote down where the functions are. Then came the hooks, which
only counted and passed everything on (B3a). To find the blood among thousands of textures, the plugin listed **each
shape of texture** with the time it first appeared. Look at the list when a match starts and when somebody begins to
bleed: what is new? This gave 256x256 working maps, and 512x512 and 1024x512 textures for each wrestler.

At the same time the shaders were identified. The game's packs were unpacked, the checksum of each shader noted
(`hardway_shaders.txt`), and compared with what the game used. The log could now say "painter pass *liquid 03* draws into
wrestler 2, head".

**Done when** the log names the right wrestler as soon as somebody bleeds. *Code: `watcher.cpp`, `textures.cpp`.*

## Stage B3 and B4: Touch

*Goal: prove that a change arrives on the screen.*

- **MapScale:** make the working maps larger than the game asked for. If the picture changes, it is the right texture.
- **Capture (B4a):** save what the game uploads as files, and look at it on the PC. *Code: `capture.cpp`.*
- **HiRes:** make the wrestlers' textures larger. On its own this puts the blood into one corner, because the game still
  paints into the old area. So the drawing area must be scaled too. *Code: `hires.cpp`.*

Developer tools like these stayed in the plugin, switched off.

## Stage B3 again: Living blood

*Goal: blood that ages, runs and dries.*

Between two frames the plugin now does work of its own on the blood textures. Two difficulties:

- **Resource states.** Direct3D 12 wants to know what a texture is being used for. The plugin has to know the state the
  game left it in, so it notes the game's own changes ("barriers") on every command list.
- **What is new?** The game only gives the total amount of blood. Comparing with the last tick shows where it has just bled.

Then the look, from simple to complex: ageing (`psA`), drips (`psF`), and the liquid film (`film.hlsl`).

To see what was going on, the **blood viewer** (F6) records the textures as files. *Code: `blood_pass.cpp`, `viewer.cpp`.*

## The game's shaders, first part

*Goal: the skin shows what the plugin calculates.*

The plugin can write streams and freshness into the texture, but the game's skin shader ignores them. This is where
`hardway.cak` begins: turn the skin and head shaders into text, insert code, assemble, sign, pack.
[Chapter 3](03-game-shaders.md) has the method. Smooth reading, the colours of fresh and dry blood, and sweat drops are
all in here.

## Stage B5: Which way is down?

*Goal: blood follows gravity in any pose.*

Until here, "down" was a fixed direction in the texture (`HeadFlowDir`, `BodyFlowDir`). That fits a standing wrestler and
fails for a lying one. The solution turned the problem around: let the **shader tell the plugin**. The skin shader writes
"down" into a map while it draws, and the plugin reads it a tick later.

The hard part was a place for the shader to write to, without a free slot in the game's root signature. The answer:
descriptors at the very end of the game's heap, and an unused table that is switched around each draw.
*Code: `gravity.cpp`.*

## Stage B6: Falling drops (unfinished)

The plugin's half exists: spawning, falling, drawing, hiding behind objects. The shaders' half, which would tell the
plugin where in the world the skin is, never made it into the released `hardway.cak`.
See [Two unfinished features](01-how-it-works.md#two-unfinished-features). *Code: `drops.cpp`, `scene_depth.cpp`.*

## Stage B7: Clothes, matches and the mat

*Goal: blood that leaves the skin.*

With a buffer that all shaders can write to, they can share things: skin writes blood by position, clothes read it. Then
come the problems, and the code shows how each was solved:

- Stains must not stay in the air when the wrestler moves. So they are filed by the *first* position of each vertex.
- Different pieces of clothing must not share stains. So each mesh gets a number (`BloodItId`).
- Stains from the last match must go. So there is a match counter.

The same buffer has a clock, and with a clock the mat can get dirty in five minutes.

## Finishing: menu, defaults, release

A menu (Dear ImGui) on F4, sensible settings, developer tools off, a README, the name: the plugin still says
"formerly BLOODIT" in its log.

## What can be learned from it

1. **A log is half the work.** You cannot see inside the game, so let the plugin tell you.
2. **Build tools that show you things.** Capture, viewer and shape list are small, and they replace guessing.
3. **Change one thing, then look.** With two changes, you do not know which one broke it.
4. **Test the setting that nobody uses.** v1.0 has a crash with `Gravity=0` and `Film=1`. It was found only when both
   were tested together ([details](changes-from-v1.md)).
5. **Back up your source.** This repository had to be rebuilt from a compiled file. Use git, and push it somewhere else.

Next: [Make a mod like this with your own AI](05-make-your-own-with-ai.md)
