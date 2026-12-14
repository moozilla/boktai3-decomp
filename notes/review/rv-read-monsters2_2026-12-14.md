# Review rv-read-monsters2, 2026-12-14

Independent review of lane read-monsters2 (`claude/wk-read-monsters2`, note
`notes/read-monsters2_2026-12-14.md`, document `docs/subsystems/monsters.md` sections Crow,
Mimic, Ghoul, Bat, Bee, Sword). Branch `claude/wk-rv-read-monsters2`, cut from the worker's
branch; no PR.

## 1. Merge with main (batch 164)

Four conflicts (`bee.c`, `crow.c`, `mimic.c`, `octopus.c`), all where the worker's names met
main's `gPlayers[n]->position` -> `gPlayers[n]->body.position` and `SceneVec` ->
`ContactPosition`. Resolved by keeping the worker's side and applying main's renames; the
`Crow_Dive` copy lost its `(struct ContactPosition *)` view, as on main. `make`:
`build/boktai3.gba: OK`; `tools/test_all.py` passed. Pushed as 484d00aca8.

## 2. File and unit moves

| Item | Verdict | Evidence |
|---|---|---|
| `bat_restore.c` -> `ghoul_reactions.c`, `Bat_*` -> `Ghoul_*` | KEEP | Statically, the seven functions are referenced only from `Ghoul_Init`, `Ghoul_RiseAfterHiding` and `Ghoul_UpdateProbeApproach`; `Bat_Init` installs `Bat_UpdateStagger` / `Bat_UpdateDefeatBlink` instead. Measured (probes on all seven entry points plus `Ghoul_Update` and `Bat_OnUpdate`): `staged-registry-ghoul` ran `Ghoul_Revive` (80 calls) and `Ghoul_UpdateDefeat` (59), `pilot-white-forest-ghoul` ran `Ghoul_UpdateDefeat` (44), always with r0 = the Ghoul; `staged-registry-bat` ran 1,582 Bat updates and none of the seven. A Bat hit was not reached in any recipe, so the "never for a Bat" half rests on the install tables. |
| Sword tail of `ivy.c` -> `sword/sword_task.c` | KEEP | `tools/unit_files.py`: `ivy.c` ends at `Ivy_Create`, `sword_task.c` is the contiguous run 080F1C08..080F2700 that follows; its functions are referenced only from `src/monsters/sword/`. |
| 17 files + `phase_object.h` -> `src/monsters/sword/`, 69 `Sword_*` renames | KEEP | `reorg.py --check`: 0 paths; `judged.py --check`: exit 0; no removed name is still used by a tool (`demake/pack.py`, `cutscene_steps.py`, pilot segments: scanned every tracked file for the 146 removed names; the hits are PROGRESS.json, rename logs and comments). One pre-existing filename mismatch left alone: `Sword_HandleUnusedComponentState.c` defines `Sword_UpdateInactiveComponent` (the old name is a key in coverage/notes tables). |
| `tools/subsystems.py --regroup` | clean for monsters | The only rows it rewrites are Player rows from batch 164's renames (committed here). |

## 3. Names re-measured

Two names per family, weakest first, with runs of my own (`tools/emu/harness`, `probemem` on the
family's update; scripts in `build/rv/`, not committed). Offsets: state word 0x2A8, control
0x2B5, health 0x9C, position 0x5C/0x60, heightOffset 0x2EA.

| Family | Name | Verdict | Evidence |
|---|---|---|---|
| Ghoul | `discKind` | RENAME `discGroundTime` | Not a kind: `SunDiscPool_SpawnDisc` stores it as the disc's `timer`; `EffectPool_UpdateSlots` runs `SunDiscEffect_Update` in disc state 3 (landed), which counts it down and then sets state 4 (`SunDiscSprite_Update`, blink-out). Read, not measured: neither Ghoul recipe throws a disc after the probes start (a `SunDiscPool_SpawnDisc` probe never fired). |
| Ghoul | `Ghoul_Revive` | TRUE | `staged-registry-ghoul`: control 0xD for 80 frames, health 1 during it and 110 (full) at its end, then action 0. |
| Crow | `diveSpeed` | TRUE | `staged-registry-crows` (`'P'` third value 30): behavior 1 under control 0x25 moved 29.2-29.4 a frame horizontally for 71 frames. |
| Crow | `speed` | TRUE | Same run (`'P'` second value 24): flight under controls 1 and 2 moved 23.3-23.8 a frame. |
| Mimic | `leapSpeed` | TRUE | `pilot-screamer-mimic` (`'s'` 16): each leap (action 15, control 0x23, 24 frames) moved 12.4-15.4 a frame on average, rising 22 at its start; the code's 16 - 2 + 0..3 less truncation. |
| Mimic | `wakeHealth` | TRUE | Same run: 285 = 570 / 2; hits to 445 and 316 left it closed, the hit to 204 started the alert (phase 1) the next frame. |
| Bat | `height` | TRUE | `staged-registry-bat`: `heightOffset` equals `height` (95) at both placements (frames 1497 and 2309). |
| Bat | `BAT_ACTION_TURN_TO_HEADING` | TRUE (weak) | Same run: the one frame of action 1 turned the body from 64 to 193, then the curve flight. |
| Bee | `BEE_BEHAVIOR_DIVE` | TRUE | Staged Bee: behavior 3 under control 0x26 for 9 frames, its motion vector growing 23 a frame (speed 24, `Bee_DiveAtPlayer`). |
| Bee | `BEE_BEHAVIOR_WIND_UP` | TRUE | Same run: 48 frames under 0x25 before every dive (40 frames, then the animation's restart). |
| Sword | `SWORD_MODE_LAND` (4) | TRUE (weak) | `pirate-island-sword` with screenshots: mode 0 for 441 frames, mode 4 for 142, mode 5 after; the swords come down into view as silhouettes at the end of mode 4. |
| Sword | color pulse (`Sword_RampColorRed` .. `Sword_FadeRed`) | TRUE | Same run: from the start of mode 5 the standing sword glows red and fades, alternating. |

### The Bee: "no room places one" is WRONG

`tools/testbench/catalog.json` lists three shipped `chara E131` calls, in procedures 1557-1559
(`spawn_bee_1..3` in `gclfiles.py enemy_spawners`, enemy kinds 38-40). Spawners 1554-1556 call
them and are reached from ten scenes: Ancient Tree 3504, 3516, 3651, 3675, 3718, 3724, White
Forest 3905, Pirate Island 4821, Dark Castle B 5634 and 5657 (for example `ancient_tree_3504`
runs `proc_3279(0xcdc6, ..., proc_1554)`). `docs/BUGS.md` already records Bee curve builders in
ordinary play (`auto/pilot-continuous`). So the Bee is not unused content and does not go in the
unused-content list. The stage scan misses spawner-library placements; the doc now says so.
The staging itself is sound for the behavior cycle: it passes `spawn_bee_1`'s literal options;
the ones the spawner computes from the enemy level set health, damage and drops only.

## 4. Nothing hidden

* Linter, whole tree, worker base c7db374ab3 vs worker tip: 4,685 -> 4,684 warnings in this
  count (the worker's 5,006 -> 5,005 counts the same delta). Every other change is the same
  warning respelled by a rename. The one that went: `crow.c` had two identical one-use flag
  tests, `Crow_TestAnimationFlags(state, 4)` and `Crow_TestFlagsValue(body->flags, mask)`
  (two `single-use-predicate` warnings); the worker merged them into one
  `Crow_TestFlags(struct Crow *, mask)` used at both sites, which draws one `literal-param`
  instead. Both test `Crow.flags`; a real dedupe, not a hidden concession.
* `Dog_UpdateGetUp` clean -> minor: dog.c had to include the Mimic enums because the first
  five Mimic actions (`Mimic_WaitClosed` .. `Mimic_Land`, 080E6848..080E6E08) sat at the end
  of `dog.c`, reading `struct Mimic` through views (`struct Dog *`, `struct MimicHomeView`).
  Not a truthful dependency: the Dog code never uses a Mimic value, and the five functions are
  contiguous with `mimic.c`. Fixed: they moved to the head of `mimic.c` (a unit is a
  contiguous run, so both units stay legal), now take `struct ChaseActor *` and read `struct
  Mimic` (the `struct Dog *` parameter and `MimicHomeView` are gone), and `mimic_states.h`
  is folded back into `mimic.h`. `dog.c` and `mimic.c` match; `Dog_UpdateGetUp` is clean
  again. Linter on dog.c + mimic.c + mimic.h: 164 -> 164, none new.
  Census dog + mimic: 44/23/42 -> 45/21/43 (clean/minor/hard). The extra hard is
  `Mimic_RecoverFromHit`: including `scene_actor_chase.h` (for `Chase_TakeArrived`) lets the
  census see the padded `SceneActorChaseTarget` view inside the shared
  `SceneActorChase_TrackPlayer` helper. The code is unchanged; the steering was already there.
  One view remains in `Mimic_Land`: `((struct ChaseFlags40 *)flags)->bits &= ~bit` (the s16
  bitfield store is what matches).

## 5. Document test

(in progress)
