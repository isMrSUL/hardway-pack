# 5. Make a mod like this with your own AI

You do not have to be a graphics programmer to make such a mod. An AI coding tool can write most of the code. Your part
is the one it cannot do: **have the idea, play the game, look closely, and say what is wrong.**

This guide works with **Codex**, **Claude Code**, and any other AI that can read files and run commands on your PC. With
an AI that only chats, it works too, but you copy the files and error messages back and forth yourself.

## Before you begin

- **Your own game, offline.** Use mods in offline matches only. Online they can be unfair, and they can get you banned.
  Check the game's terms.
- **Do not share the game's files.** Share patches and tools, like this repository does. That includes public chats.
- **Back up.** Copy your saves. Use git from the first day, and push it to a private repository.
- Install the programs from [Building it](02-building.md#what-you-need).

## Set up

1. Get this repository and open a terminal in its folder.
2. Start your AI there:

   | Tool | Start | Reads by itself |
   |---|---|---|
   | Codex | `codex` | `AGENTS.md` |
   | Claude Code | `claude` | `CLAUDE.md`, which points to `AGENTS.md` |
   | Cursor, Copilot and others | open the folder | many read `AGENTS.md`; otherwise say "Read AGENTS.md first" |
   | Chat only | in the browser | nothing: paste `AGENTS.md` and the files you are working on |

3. First prompt:

   ```
   Read AGENTS.md and docs/01-how-it-works.md. Then explain to me in simple words what happens between a wrestler
   getting hit and blood running down his face. Name the files. Do not change anything yet.
   ```

   Compare the answer with [chapter 1](01-how-it-works.md). If it fits, the AI has understood the project.

## How to work with an AI on a mod

1. **One small step at a time**, each with something you can check in the game.
2. **Say what "done" looks like.** "Make the blood better" is a wish. "Streams should be half as wide, but just as long" is a
   task.
3. **Give it the facts.** After each test, give it `hardway.log`, a screenshot, and one sentence: what did you expect, what did
   you see?
4. **Make it measure.** If the AI guesses, say: "Do not guess. Add log lines that would prove it, and tell me what to do in the
   game."
5. **Look for the cause, not for a plaster.** If the third fix does not help: "Stop. List everything you assumed. Which of it
   have we never checked?"
6. **Commit after every step that works.** Then a bad idea costs you minutes and not days.
7. **Do not simply believe "it works".** Ask: "What exactly did you test? What did you not test?"
8. **Start a new chat for a new task.** Have the AI write what it found into a notes file, and let the new chat read it.

## Path A: change this mod

The fastest way. Everything is there, and you replace one thing.

**1. Build it unchanged.**
```
Build the plugin without the menu, as described in docs/02-building.md. Then run the test in the stand-in game and
show me the result. If a program is missing, tell me which one and where to get it. Do not install anything by yourself.
```

**2. Change one number.**
```
Fresh cuts bleed in pulses. Find where that is decided, and make the pauses between the pulses twice as long.
Explain the line you change. Build, run the test, and tell me how I can check it in the game.
```

**3. Change a behaviour.**
```
I want blood to dry faster at the edge of a stain than in the middle. First give me two ways to do this, with what is
good and bad about each. Wait for my choice before you write code.
```

### Ideas for a first change

| Idea | Where | Difficulty |
|---|---|---|
| Other timing or speed of the streams | `film.hlsl` | easy |
| Other colours for blood on clothes, mat dirt that comes faster | `cak/patches/*.ll` | medium |
| Mat and sweat settings in the F4 menu | `menu.cpp`, `gravity.cpp`, `cak/patches` | hard |
| Finish [falling drops and streams from head to body](01-how-it-works.md#two-unfinished-features): the skin shaders must also write the position map | `cak/patches/yCh_*.ll` | hard |

For the last one:
```
Read "Two unfinished features" in docs/01-how-it-works.md, all of docs/03-game-shaders.md, and tests/test_game.hlsl,
where the test shaders already fill the position maps. The patched skin shader works out its place in the world for the
gear hash. Plan how it could also write it into the position map (slot + 64), with .w = 1. Which lines are needed in
the patch, and how do we check the result without the game? Plan first, no code.
```

## Path B: your own mod for this or another game

Here you walk the road of [chapter 4](04-how-it-was-made.md). Copy a prompt, replace the words in `<...>`, and only go on
when "done when" is true.

**Step 1: Find out what you are dealing with**
```
I want to change <what> in <game>, offline, on my own PC. The game is in <folder>; only read it, never write there.
Find out which graphics interface it uses, how its archives are packed, which tools exist to open them, and how
mods are loaded. Write what you find into NOTES.md, and separate what you know from what you assume.
```
*Done when* you know the graphics interface (this mod: Direct3D 12) and can open an archive.

**Step 2: Get in and do nothing**
```
Write the smallest possible plugin for <mod loader>: it writes one line into a log file and does nothing else. Look at
dllmain.cpp and log.cpp in the Hardway Pack as an example. Tell me how to install and remove it.
```
*Done when* the log has a line and the game runs normally.

**Step 3: Watch**
```
Now add hooks as in hooks.cpp, but only count and pass on: which textures are made (size, format, time), and which
shaders are used. The log must stay readable: each kind once, and a summary every minute.
Then tell me exactly what to do in the game so that <the thing> stands out in the log.
```
*Done when* the log changes at the moment when <the thing> happens.

**Step 4: Prove that you have the right one**
```
Our candidate is <texture or shader>. Suggest the smallest visible test to prove it, for example making it all green.
If I do not see it in the game, what would that mean?
```
*Done when* you see green. Do not skip this step: everything after it stands on it.

**Step 5: The first real change**
```
Now do <the simplest version of the idea>. Make every value I might want to change a setting in the .ini file.
Restore everything you change in the game's state. If something fails, log it once and switch the effect off.
```

**Step 6: If the game's shaders must change**
```
Read docs/03-game-shaders.md in the Hardway Pack. Copy the pack with <shader> out of my game into a separate folder.
First take one shader apart and put it together WITHOUT any change, and show that the result does the same.
Only then insert a single visible change.
```
*Done when* the unchanged shader works in the game, and then the changed one.

**Step 7: Make it good**

Now play, and tell the AI what you see. This is the longest part, and the one where you count the most.
```
Test: <what I did>. Expected: <...>. Saw: <...>. The log and a screenshot are attached.
Give me the three most likely causes, and for each a quick check that would rule it out.
```

**Step 8: Release**
```
Check the project before I publish it: test every setting in the .ini on its own and in pairs, look for anything that
belongs to the game or is private (paths, names), and write a README with install, uninstall and known problems.
```

## When things go wrong

| You see | Ask or do |
|---|---|
| The game crashes at the start | Take out the plugin, then the .cak: which one is it? Then switch off half of the settings, then half of the rest. |
| The game crashes after a while | "Run the stand-in game with `--debug`. What does Direct3D complain about?" Typical: wrong resource state, or memory that is freed while the card still uses it. |
| No crash, but nothing to see | Read the log. Was the shader recognised? Did the pass run? If the log says yes, make it green (step 4). |
| Black or flickering objects | Usually something on the command list was not put back, or two passes write at the same time. |
| It worked until the game was updated | [When the game is updated](03-game-shaders.md#when-the-game-is-updated) |
| The AI goes round in circles | New chat, `NOTES.md`, and only the facts. Or ask another AI to look for the mistake. |

## If you lose your source code

It happened to this mod. The rebuild took these steps, and an AI can do them with you **for your own program**:

1. Save the released files somewhere safe before doing anything else.
2. Decompile: **Ghidra** (free) turns the DLL into rough C. Shaders inside it can be taken apart with `dxc -dumpbin`.
3. Collect all text in the file. Log messages tell you what each function is for.
4. Rewrite it function by function, with real names.
5. Build a test that runs the old and the new version with the same input and compares the results. Here this found
   mistakes in the rewrite, and also mistakes in the original.

Then share it, so that others can learn from it. That is what this repository is for.
