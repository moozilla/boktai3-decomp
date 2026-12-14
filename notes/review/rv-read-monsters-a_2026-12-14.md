# Review rv-read-monsters-a (reviewer A), 2026-12-14

Tags: #review #monsters #readability

Branch `claude/wk-rv-read-monsters-a`, from `origin/claude/wk-read-monsters` (the worker's
fourteen merged families) with current origin/main merged in (one conflict, `docs/INDEX.md`,
regenerated). Families reviewed here: armor, vorn, skeleton, axe, mummy, dog, centipede (in that
order). Reviewer B takes golem, ivy, lun, slime, ghost, octopus, spider.

## Hand-off (keep current)

Done: armor. Next: vorn, skeleton, axe, mummy, dog, centipede; then the document test and the
Crow/Bee claim. Method below; the measuring scripts live in `build/rv/` (not committed; recreate
from the description if the worktree is gone).

## Method

* Emulator: a port-coverage recipe (`tools/portcov/recipes/*.json`, a bank checkpoint plus
  key runs per input poll) converted to a `tools/emu/harness` script (`holdt` per key run,
  `fasttick 8219B24` on `Input_UpdatePadStates`, `rtc`/`lux` from the recipe), with a
  `tickdump` of the monster's members per poll. Registry monsters are read through
  `probemem` on their update; task monsters (Armor) through `task:8:<destroy>+OFF`.
  Offsets come from agbcc itself (a one-line `offsetof` table compiled with the repo's
  agbcc), not from the header comments.
* Linter: `tools/concessions.py --no-compiler` per family on an export of origin/main and on
  this branch, compared per file, kind and line text.
* Census: `tools/readability.py --list --class all src/monsters` on both trees, matched by
  address (names changed).

## Verdicts

| Family | Verdict | One line |
|---|---|---|
| armor | KEEP AND FIX | Layout confirmed by a fight log; 3 behaviors and 3 actions renamed from measurement; the Hits section missed the guard-depletion break |

## Armor

**Structure.** The fight log reads `health` 0xB1C, `guardHealth` 0xB20, `flags` 0xB32, `kind`
0xB38, `behavior`..`actionReady` 0xB3C..0xB41, `circleDelay` 0xB45 and the 0x1120 block
through the task list (not through any function the worker cited), and every one behaves as
named: health falls by the hit's damage, flags bits switch exactly with the named events,
`behaviorCounter` counts frames from 1, the decision block's `step` byte and `attackCooldown`
halfword (0x1122) separate cleanly (180, counting down after each hit). No reader outside
`src/monsters/armor` uses `SceneCombatActor`. One layout; the twelve `Armor_Decide*` units still
use private views (`ArmorSelection`, ...), which the worker listed for the Fable list.

**Measured** (Bronze Armor, `pilot-sealed-prison-bronze-armor`, bank 0004, 4,608 polls):

| Name | Result | Evidence |
|---|---|---|
| `ARMOR_BEHAVIOR_INTRO_HOLD`, `INTRO`, `ARMOR_FLAG_SCRIPTED` | TRUE | flags 0x8001 in INTRO_HOLD for 324 polls, INTRO 233, then SCRIPTED clears and APPROACH starts |
| `ARMOR_BEHAVIOR_APPROACH` + `ARMOR_ACTION_WALK` | TRUE | distance to the player 2,172 -> 379 |
| `ARMOR_BEHAVIOR_FACE_AND_SLAM` / `FACE_AND_SWING` / `FACE_AND_SLAM_FORWARD` | TRUE | actions SLAM (9), turn then SWING (6), SLAM_FORWARD (29) at close range |
| `ARMOR_BEHAVIOR_RESET` / `ARMOR_ACTION_RESET` | RENAME -> `FLINCH` | starts on the poll of every unguarded hit (health drops, `ARMOR_FLAG_RECOIL` set), 23 polls, then the decision resumes; `Armor_ReceiveColliderContact` sets it for an unguarded hit |
| `ARMOR_BEHAVIOR_RESET_FAST` / action | RENAME -> `FLINCH_CRITICAL` | set by the same routine for a critical hit (`costFlags & 8`), guarded or not (read; no critical in the run) |
| `ARMOR_BEHAVIOR_GUARD_SLOW` / `ARMOR_ACTION_GUARD_SLOW` | RENAME -> `GUARD_BLOCK` | eleven times, each on a hit taken with `ARMOR_FLAG_GUARDING` (health -8, guard -16), 10 polls, then GUARD_HOLD; nothing "slow" about it |
| `ARMOR_BEHAVIOR_GUARD`, `GUARD_HOLD`, `ARMOR_FLAG_GUARDING`, `guardHealth` | TRUE | flags 3 while guarding; guard 180 -> 4 by 16 a hit |
| `ARMOR_BEHAVIOR_BREAK_ARMOR`, `ARMOR_ACTION_SHED_ARMOR`, `ARMOR_FLAG_ARMOR_BROKE` | TRUE | at guard -12: flags 0x143 -> 0x140 (ARMORED cleared, 0x100 set); health 240, above the threshold 180 |
| `ARMOR_BEHAVIOR_DEFEAT`, `ARMOR_FLAG_DEFEATED` | TRUE | at health 0, flags 0xC0, 70 polls, then the task is gone |
| `attackCooldown` (0x1122) | TRUE for most kinds, odd for Bronze | Bronze holds its guard (step 1) while it is above 0; set to 180 by each hit |

Document fix: "Hits" said the armor breaks only when health drops below `guardThreshold`; the
measured break was the guard-depletion branch. Rewritten with the measured sequence.

**Linter** (armor dir + header, `--no-compiler`): 103 -> 103, same kinds. Every changed line is a
literal spelled as an enum or a unit renamed (`Armor_UpdateAlignedChargeWithRecovery` ->
`Armor_DecideFlame`, ...); no warning disappeared.

**Census** (by address): hard->clean 38, minor->clean 42, hard->minor 8, minor->hard 1. Read five
that moved to clean: `Armor_DispatchBehaviorUpdate`, `Armor_BehaviorScriptedVisibility`,
`Armor_BeginPartSpinup`, `Armor_DampPartMovement`, `SpinningApproach_UpdateApproach`: all read
as plain code through named members now (they were private views with byte-offset names).
`Armor_BehaviorScriptedVisibility` makes the reported bug visible: it decrements
`behaviorCounter` and the dispatcher increments it after every call (left in Unknowns, not run).
