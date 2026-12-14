# Review rv-read-scene, 2026-12-14

Reviewer of `claude/wk-read-scene` (worker note `notes/read-scene_2026-12-13.md`, document
`docs/subsystems/scene.md`). Branch `claude/wk-rv-read-scene`: the worker's twelve commits,
a merge of origin/main (batch 159: `Player.facingAngle`, `BossActor.stepFlags`; merged cleanly,
no scene file used either old name), and four review commits. Not merged; no PR.

## Verdicts

| Item | Verdict | Why |
|---|---|---|
| `struct Bat` (one layout through `RoomActor.context`) | KEEP AND FIX | Offsets checked with a clang offsetof dump against the old `SceneActorControlMotionState` view and every reader (flags 0x3D4 ... initialPosition 0x434, size 0x43C) and against RAM in play (below). Fixed: `Bat_Init` set `flags |= 2` by number |
| Bat flag names | KEEP AND FIX | ROOSTING, DIVING measured TRUE. RECOILING -> **RETREATING** (set by a landed bite; the bat backs off). GROUNDED: never set in play, stays low |
| Bat function names (44) | KEEP AND FIX | `Bat_UpdateAttackRun` -> **`Bat_UpdateRetreat`**, `Bat_UpdateTimedFacing` -> **`Bat_UpdateRetreatAnimation`**, `SceneActorControl_TickSway` -> **`Bat_TickSway`** (only the Bat calls it; it moves `Bat.sway`); static tables `sBatFlightBehaviors`, `sBatScriptedCallbacks`, `sBatFlightSpeeds` |
| Drawable types instead of the registry's padded views | KEEP | Offsets equal (sprite.flags 0, graphics 0x2C = old `animation`, tile.flags 0x28, tile.palette 0x68). The two views stay, documented, for the monster units; folding them is the monsters lane's job |
| Leftover views | FIXED | `SceneActorControlPositionView` (0x3FC) had no user: removed. `SceneActorControlState` stays for bee.c and lun.c (`flags3D4`), outside this slice |
| Linter 5,016 -> 5,014 | TRUE | Both are `field-address` in the old `SceneActorControl_ApplyRecoveryContact.c`: an inline `ControlFlags(state)` returned `&state->flags3D4`, used twice. Now `Bat_OnAttackHit` writes `bat->flags` directly; no helper hands back an address and nothing else was respelled. Measured `--no-compiler`: 5,010 -> 5,008 on the worker's base and tip, and origin/main 5,010 -> this branch 5,008 |
| Named constants (21 files) | KEEP AND FIX | Sampled 17: the `MONSTER_CATEGORY_*` cases match each class's `MonsterInit_SetCategory`; `CONTACT_COLLIDER_DISABLED` (4) is the bit `Collision_ProcessPairs` skips; `ROOM_ACTOR_STATUS_INTERACTING`, `TERRAIN_CELL_*` right. Unfinished: `SceneActorReaction_BeginDefeatBurst` mixed names with 4, 24, 25, 3; `SceneActorRegistry_RegisterCategoryReceiver` and collider.c's three `flags & 4` kept literals. Fixed |
| Collision renames | KEEP AND FIX | `fifth = (damage * 5) >> 5` is 5/32, not a fifth: now `step`. `Collider_Init`'s `attributes` named a value stored only in the never-read `unknown8`: neutral `value` like the other setters. The helpers' `a`/`b` -> `attacker`/`defender` |
| Terrain, nav mesh, path renames | KEEP | `minCellX`..`endCellZ` agree with `NavMesh_IsPointInsideRegion` (end exclusive); locals honest |
| Registry manager | KEEP AND FIX | `linkedCount` TRUE (LinkActor refuses at 20, UnlinkActor decrements). `linkCount` next to it read as the same thing: now `totalLinks`. Its getter `SceneActorScript_GetManagerField62` is called only from ghost/crow/lun: rename left to the monsters lane |
| Ten default tables | KEEP | Named after the RoomActor slots they fill |
| Commit-message rename (`ApplyBackAttackBonus`, `ApplyDamageScales`) | CONSISTENT | 8dfc94cc2f's message described it; 9788c9a695 applied it. Tree, doc and functions agree; no old name left |
| `docs/subsystems/scene.md` | KEEP AND FIX | see the document test |

## The Bat measured

Recipe: `tests/scenarios/bat_room.txt` (scene 4148, entrance 7, player moved among four bats
placed by `place_bat`), state loaded in `tools/emu/harness`, `probemem` on `Bat_OnUpdate`
(state/phase/behavior, flags, curveProgress, waitTimer, heightOffset, health, elapsed,
bobPhase, sway, fadeFrame, tracking.distance, position), probes on 10 Bat functions, `watch`
on the four flags words; 1,800 frames standing still, then sword swings.

| Name | Result | Evidence |
|---|---|---|
| `BAT_FLAG_ROOSTING`, `Bat_UpdateRoost`, `Bat_WakeFromRoost` | TRUE | flags 2 from creation; (0,0,0) -> (0,0,3) two frames after noticing; flag cleared 14 frames later at the end of take-off |
| `Bat_TurnToHeading` (0,0,1) | TRUE | one frame before every (0,2,0), 163 times |
| `curveProgress` | TRUE | 0..1024, reset at each new curve |
| `bobPhase`, `heightOffset` | TRUE | 0..72 by 8; 220 roosting, 264 flying (doc: toward 260) |
| `sway` | TRUE | -136..308, inside +-320 |
| `waitTimer` | TRUE | 30 at each hover before a dive |
| `BAT_FLAG_DIVING` | TRUE | 8 set exactly when the hover ends and the bat curves at the player |
| `Bat_UpdateAttackRun` | RENAME -> `Bat_UpdateRetreat` | 31 bites (Bat_OnAttackHit on colliderB), each followed by (0,2,1) and flag 4; the bat flies off to about 255 units, hovers, dives; 29 of 29 completed ended that way, none in (0,0,4) |
| `BAT_FLAG_RECOILING` | RENAME -> `BAT_FLAG_RETREATING` | set with the retreat, cleared by `Bat_ResumeFlight` when it hovers |
| `attackInterval` | TRUE (reading), value measured | 180 in this room (keyword 'g'); re-arm cadence not watched |
| `BAT_FLAG_GROUNDED` | low, unchanged | never written nonzero (the watch saw only 0 and 2 at creation) |
| defeat path | TRUE | one swing: 25 -> -116; (3,0,0) 62 frames, then (1,0,2) |

## Ten functions that moved to clean, read

Clean to a person: `Bat_SetCurveEndpoints`, `Bat_AdvanceCurve`, `Bat_StartCurve`, `Bat_TickSway`,
`Terrain_GetHeightDifference`, `NavMesh_IsPointInsideRegion`, `Collision_ProcessPairs` (now
with the named disable bit). Shed a token only:
* `Bat_ClearPursuit` (minor -> clean by `m` -> `mask`): still three `mask` blocks and raw 0x100
  and 8, and a stale comment naming the old function. The plain `&= ~0x100` form mismatches
  (tried); the comment is fixed, the blocks stay as the tree's flag idiom.
* `Bat_Destroy` (hard -> clean by local renames): kept `drawable + 0x20` and `mask = 0x100`
  locals. The raw offset is now the tile drawable's `tile` member (matches); the mask locals stay.
* `Bat_UpdateFacingAnimation`: `restart = changed` writes a flag known to be 0 there; it reads as
  steering the census cannot see. For the Fable list.

## The document test

Eight questions, cheapest model, the doc and `src/scene` only. Answers I checked against the
code and the run above:

1. Creation and keyword 'T' (`Bat_Create`, `Bat_Init`, ROOSTING, shadow off; else `Bat_RestartFlight`).
2. State 0 / phase 2 / behavior 1: `stateCallbacks[0]` -> `activePhaseCallbacks[2]`
   (`SceneActorState_DispatchBehaviorOrYield`) -> `behaviorCallbacks[1]` = the retreat.
3. Replacing a table: overwrite the slot after `SceneActorBehavior_InstallCallbackTables`
   (`Bat_InstallActionCallbacks`, `_InstallFlightBehaviors`, `_InstallScriptedCallbacks`).
4. Sword to bat: `PositionQueue_FlushPending` -> `Collision_ProcessPairs`, the five skips,
   `Box_Overlaps`, `Bat_OnBodyHit`.
5. Flight speed: `{2,3,4,6,7,9,10,12}` by `curveProgress >> 7`, +6 diving (`Bat_GetFlightSpeed`).
6. After a bite while pursuing: retreat to 512, hover 30 frames at about 255, dive, circle.
7. Waking: `Bat_TryNoticePlayer` (tracking flag 2, 0x200 vertical, `tracking.limit`) -> flag
   0x80 -> `SceneActorPlacement_ConsumeCallbackFlag` -> `Bat_WakeFromRoost` -> (0,0,3).
8. Defeat: (3,0,0), `Bat_UpdateDefeatBlink`: animation 10, blink 30, defeat script, bestiary,
   drop script, (1,0,2).

| | Score | Misses |
|---|---|---|
| Before (worker's doc) | 7 / 8 | Q6 wrong: followed the doc's "ends at stepDone -> drift" and missed the hover-and-dive branch (the doc called 0xFDE8 "gives up"). It also caught a doc error on Q7: the wake row said the gate clears ROOSTING |
| After (fresh agent) | 7.5 / 8 | Q6 steps right, but it thought the dive loops inside (0,2,1); it also found that the doc named the wrong dispatcher for the wake gate and overstated "bites are ignored". All three are now fixed in the doc and `bat.h` |

Doc fixes: wake, take-off, fly, circle (256 units), retreat (was "attack run"), drift, bite
rows; a Measured paragraph; numbers table (0xFDE8 is a squared distance, the two radii);
`ApplyDamageScales` only applies when the attacker's `damageScale` is not 64 (the solar bonus
too); `Bat_TickSway` was a name that did not exist.

## Checks

Every touched unit matches (`tools/check.py`). `nice -n 10 make -j4`: `build/boktai3.gba: OK`
(after the merge and after the review commits). `tools/test_all.py`: see the final commit.
Linter after: 3 errors, 5,008 warnings `--no-compiler` (origin/main 5,010); no kind rose.
`tools/portcov/judged.py --check` passes.

## What remains unreadable or open

* `SceneActorScript_GetManagerField62` -> `SceneActorRegistry_GetTotalLinks`: three callers in
  monsters (ghost, crow, lun).
* The `SceneActorRegistrySequenceDrawable` / `TileDrawable` views and `SceneActorControlState`
  (bee.c, lun.c): monsters lane.
* `ContactCollider.unknown3C` is the attack power (cross-lane rename); `unknown8` is written by
  three setters and never read.
* The Bat's own units still live in `src/scene/actor/control/`; they belong beside
  `src/monsters/bat.c`.
* `Bat_UpdateRetreatAnimation`'s end condition counts ticks of the player's
  `facingChangeEffects`; the retreat's drift exit never happened in play.
* `SceneActorControl_IsEnabledForScene.c` fails clang-format on origin/main already.
