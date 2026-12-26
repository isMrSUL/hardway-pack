# Differences from the released v1.0

The rebuilt plugin should behave like the released one. These differences are on purpose.

**Fixed**

- **Crash with `Gravity=0`.** In v1.0, turning off "Real gravity" while the streams were on (`Film=1`) made the plugin use
  a buffer that did not exist. Direct3D then drops the graphics card, which most likely crashes the game. Now the
  streams run without it, using the fixed directions `HeadFlowDir` and `BodyFlowDir`.
  *If you use the released v1.0: leave Real gravity on.*
- **Table of render targets filled up.** v1.0 also counted the plugin's own render targets and stopped noticing new ones
  after 512. The log also got extra lines from this.

**Tidied up**

- When the game reuses the memory address of an old texture, the old entry is forgotten. When a list is full, the oldest
  entry makes room.
- "Table is full" is not written to the log again and again.
- `ReportEverySeconds=0` no longer makes the report loop spin.
- The log line about crash dumps no longer mentions a helper script that is lost.

**Lost**

- `build.py`, which wrote `hardway_shaders.txt`, and `tools\crashreport.py`. `cak/build_shaders.py` replaces the first one.
- The unfinished parts, notes and test versions that were never released.
