# Monster minor-review queue

Tags: #actors #animation #matching #process

Reviewed 343 of 343 minor rows under `src/monsters` in ROM order. Changed
97 (28.3%) and left 246 with per-row reasons. The retry revisited
170 rows using the original ROM listing and scoped candidate comparisons.
The row log is [notes/naturalize/codex-minor.tsv](naturalize/codex-minor.tsv).
The exact ROM matching progress for these functions stays at 100%.

- 080C4768 uses terrain cell size and center constants. Reading the coordinate
  as a halfword into an unsigned local preserves the wrapping world coordinate
  before stepping and rounding to the next cell.
- 080F0910 returns the adjacent Ivy target as a pointer and reads the named
  terrain grid width. The width inline helper changed how agbcc merged the
  directional branches. Reading the grid member in each case preserved them.
- 081826C8, 08182918, and 08182B14 use the shared combat actor and velocity
  fields for walking, running, and strafing. The strafe animation flags preserve
  the existing forward and reverse conditional.
- The typed task destruction entries, including 08202120, pass the embedded
  sprite to the declared sprite removal API. The original scalar entry point
  preserves the Thumb return sequence. The task scheduler discards its result.
- Direct flag edits often move mask setup across a field read or change the
  address register used for the update. At 080B12AC the existing halfword clear
  matched but added a literal-parameter diagnostic, even with a named mask.

Each changed translation unit passed `tools/check.py` and gained no concessions
diagnostics. Header checks ran to completion with one compiler job. The
prebuilt ELF reports `Centipede_Create` at 08004194 on the base tree. The same
stock check at its symbol inventory address 080ACBA8 verifies that dependent.
For `game_state.h`, the raw header checker reported 3581 of 3582 matching units
and the corrected address check verified the last unit.

100 of 100 changed translation units match.
