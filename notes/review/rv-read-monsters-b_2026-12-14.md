# Review rv-read-monsters-b (reviewer B), 2026-12-14

Tags: #review #monsters #readability

Branch `claude/wk-rv-read-monsters-b`, from `origin/claude/wk-rv-read-monsters-a` (reviewer A's
finished branch, which holds the worker's fourteen families and origin/main as of 01:20), with
current origin/main merged again (already up to date). Families reviewed here: golem, ivy, lun,
slime, ghost, octopus, spider (in that order); also the `FixedMonsterBase` proposal and the Sword
code in `src/monsters/ivy/`. Reviewer A's note: `notes/review/rv-read-monsters-a_2026-12-14.md`.

## Hand-off (keep current)

Done: golem. Next: ivy. Method below; the scripts live in `build/rv/` (not committed):
`conv.py` (recipe -> harness script with `probemem` lines), `ana.py` (per-actor rows where a
watched column changes), `lint.sh` + `lintcmp.py` (linter per family, origin/main export in
`build/rv/main` vs this tree), `cencmp.py` (census by address).

## Method

* Emulator: a port-coverage recipe converted to a `tools/emu/harness` script (`holdt` per key
  run counted on `Input_UpdatePadStates` 08219B24, `rtc`/`lux` from the recipe), cut where the
  monster is on screen and extended with polls of no input so the monster acts on its own.
  `probemem` on the family's update (r0 = the actor) reads up to eight members per frame;
  offsets from `tools/struct_views.py` (agbcc's layout), not from header comments.
* Linter: `tools/concessions.py --no-compiler` per family on an export of origin/main and on
  this branch, compared per file and kind.
* Census: `tools/readability.py --list --class all src/monsters` on both trees, matched by
  address.

## Verdicts

| Family | Verdict | One line |
|---|---|---|
| golem | KEEP AND FIX | Roll, turn, slide, recenter, dash windup and dash measured as named; the doc had the roll's exits wrong (a reached cell leads to behavior 7, not 2) |

## Golem

**Structure.** `probemem` on `Golem_OnUpdate` read `stamina`/`speed` (0x680), `dashMeter`
(0x688), `golemFlags` (0x628), `facingQuadrant`..`settleFrames` (0x68C) and `dashHitId` (0x634)
at agbcc's offsets, through the update (not a function the worker cited); every one behaves as
named. The deleted `GolemChargeContext` view is not missed: `stamina` at 0x680 is s16 and goes to
-10 in play (0xFFF6), so the signed type is right. One layout.

**Measured** (`pilot-ancient-tree-ivy-grab` cut at poll 4050 + 4,000 idle polls, two variant-0
Golems):

| Name | Result | Evidence |
|---|---|---|
| `GOLEM_BEHAVIOR_BEGIN_ROLL` / `ROLL`, `stamina` 120 | TRUE | 0x25 then 0x22 windup, then behavior 1 under 0x23 with stamina 0x78; speed +10 a frame |
| `GOLEM_BEHAVIOR_DASH_OR_ROLL`, `Golem_TurnAway` | TRUE | entered after a turn, control 0x26, stamina 120 -> 110; `stopPhase` 0 -> 1 -> 2, `settleFrames` to 15 |
| `GOLEM_BEHAVIOR_DASH_OR_RECENTER` | TRUE | entered at each cell reached, control 0x2B (speed -0x10 a frame, then 12 frames), stamina -30 and -30 again |
| `GOLEM_BEHAVIOR_WINDUP_THEN_ROLL` | TRUE | from 7 near the cell center, windup 0x22, then roll |
| `GOLEM_BEHAVIOR_DASH_WINDUP` (120 frames), `DASH` (0x200) | TRUE | meter 400 at stamina -10: behavior 4 for 121 frames, then 5 under 0x29 at speed 0x200 |
| `dashMeter`, `dashHitId`, `Golem_AddDashImpact` | TRUE | meter filled per cell by distance (0 -> 263 -> 326 -> 400); the dash hit the player after 17 frames: meter +200, `dashHitId` set, behavior 3 (0x27) |
| `GOLEM_FLAG_HIT` | TRUE | set by each hit; the next roll windup cleared it and lasted 3 frames instead of 69 |
| `stopPhase`, `settleFrames`, `rollHeading` | TRUE | as above; `rollHeading` takes only multiples of 0x40 |
| `Golem_Recover` (inline) | RENAME -> `Golem_BeginSlideStop` | it starts the slide to a stop at a reached cell (30 stamina) and hands over to behavior 7; nothing recovers |

Doc fixes: the behavior table said behavior 1 leaves "to 2 at each cell; 3 when stamina is 0";
measured, a reached cell leads to 7 (slide), a turn to 2, and an empty stamina mid-roll to
state 3 directly. Rows 2 and 7 now name the control they are entered under; a measured run is
quoted; the stamina numbers row names `Golem_TurnAway` / `Golem_BeginSlideStop`. The stale
"charge pursuit (tentative)" comment over `Golem_Roll` is replaced.

**Linter** (golem dir + headers, `--no-compiler`): 128 -> 128, same count per file and kind.

**Census** (by address): hard 25 -> 20, minor 20 -> 19; hard->clean 2, minor->clean 4,
hard->minor 3. Read the six that moved to clean: `Golem_SetReachableDestination`,
`Golem_HoldWindupPose` (clean to a person); `Golem_TrackTargetDestination` and
`Golem_TickFacingQuadrant` (readable; each parks its constants in a reused `mask` local, visible
steering the census does not flag); `Golem_ClearDestinationFlag` (readable, but tests state,
phase and behavior at once through `*(const u32 *)&actor->base.state & 0x00FFFFFF`, a type pun
the census does not see); `Golem_AlignRollTarget` (moved from hard because the placeholder view
types are gone, but still steered: a `u8 *heading` pointer, `*route` and `group->route` for the
same pointer, an `out` alias of `delta` with u16 casts; the worker listed it for the Fable list).
