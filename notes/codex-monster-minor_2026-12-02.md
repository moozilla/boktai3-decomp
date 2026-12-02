# Monster minor-review queue

Tags: #actors #animation #matching #process

Reviewed 343 of 343 minor rows under `src/monsters` in ROM order. Changed
117 (34.1%) and left 226 with per-row reasons. The retry revisited
192 rows using the original ROM listing and scoped candidate comparisons.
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
- The continuation recovered four more rows. At 0809DCC8 and 080E56E8, the
  callback signatures now describe the actor recovered from each scheduler
  argument. At 080B7350, the direction profile names its categories' sequence
  slots and playback flags. At 080CF3E4, the route operation exits directly
  after a successful reroute and has a void return type.
- A further pass recovered three rows. At 080C7E18, recovery compares the
  elapsed time with the first tick derived from the sequence duration. At
  08186B34, the visibility branches use the declared display member. At
  080FAA5C, the movement curve writes to the origin of the shared route probe.
  Four users of the probe slot now use its declared pointer type. The header
  check verified 628 of 629 dependents at their recorded address, and the
  corrected-address check verified the remaining Centipede unit.
- A later pass uses direct returns for the straight path result at 080D6DF8
  and handled target events at 0818BCB4. The Ivy transition at 080EE000 uses the
  named animation checkpoint tick. At 082069A8, the Vulcan Cannon constructs its
  shot origin and uses the projectile pool's typed configuration.
- At 080A4798, Spider's waypoint selection and random fallback now share the
  declared registry route. The path point layout also supplies the stride and
  coordinate members. At 080B551C, Skeleton's reroute uses the actor's
  tracking record and handles the fallback with structured control flow.
- Recoil preparation at 080A71A0 uses the existing actor motion operations.
  It keeps the original set and clear order and the warning at the flag clear.
- Three Centipede routines now test typed segment or animation records. The
  phase assignment at 080A8EBC names the marked final segment separately from
  the removed segments. The motion and heading updates at 080A9374 and
  080A9688 use the existing removed status name. Each status check still has
  its original literal-parameter warning. All 55 header dependents verified
  after checking Centipede_Create at the address in the symbol inventory.
- Ivy's part colliders at 080F2260 and Sword's follow correction at 080F5B68
  now use `ContactPosition` in place of local bitfield layouts. Ivy computes
  the net height difference before the halfword store. At 080FC998, the
  trail collider update uses `ZeroFill8` and computes the Z coordinate in one
  expression. The previous clear operation initialized its own fill word.
- Direct flag edits often move mask setup across a field read or change the
  address register used for the update. At 080B12AC the existing halfword clear
  matched but added a literal-parameter diagnostic, even with a named mask.

Each changed translation unit passed `tools/check.py` and gained no concessions
diagnostics. Header checks ran to completion with one compiler job. The
prebuilt ELF reports `Centipede_Create` at 08004194 on the base tree. The same
stock check at its symbol inventory address 080ACBA8 verifies that dependent.
For `game_state.h`, the raw header checker reported 3581 of 3582 matching units
and the corrected address check verified the last unit.

110 of 110 changed translation units match.
