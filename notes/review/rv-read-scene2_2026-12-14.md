# Review rv-read-scene2, 2026-12-14

Reviewer of `claude/wk-read-scene2` (worker note `notes/read-scene2_2026-12-14.md`, document
`docs/subsystems/scene.md`). Branch `claude/wk-rv-read-scene2`: the worker's 24 commits, a
merge of batch 161 / origin/main (fourteen monster families; no conflicts; the new
`waitTimer` rename carried into `ghost.c`, `lun.c`, `vorn_common.c`), and six review commits.
Not merged; no PR. The first pass's review (`rv-read-scene_2026-12-14.md`) is not repeated.

## Verdicts

| Item | Verdict | Why |
|---|---|---|
| `SceneActorPaletteTileView` removed | KEEP | its `palette` at 0x68 is the tile drawable's `tile.palette`; `paletteOffset` (0x5A) had no reader left |
| Player views -> `PlayerSceneBody` / `SurfaceTrack` | KEEP, not one layout | scene code no longer uses `SceneActorChasePlayer`, but `struct PlayerSceneBody` is itself a second view of `struct Player` (cast from `gPlayers[n]`). To fold it: `Player` bytes 0x24..0x6B are exactly a `struct SceneActorBody` (0x48 bytes, `position` at 0x30 = `Player.position`, `direction` at 0x2D = `facingAngle`); embedding it touches the player lane. `Player.followTarget` (`void *`) points at `movementContactFlags` (0x284), which is a `struct SurfaceTrack` (`storedTerrainCell` 0x288 is its `previousCell`, `recoveryTerrainCell` its `cell`). `SceneActorChasePlayer`, `SceneActorPaletteSequenceView` and the numbered collision readers remain for 19 monster files |
| Collider setup reads `RoomActor` members | KEEP | `attacks.first/second/flags/parameter` and `field9E/A2/A4` match the old raw offsets 0xB4/0xBC/0xCC/0xC4 and 0x9E/0xA2/0xA4 |
| Attachment slot views folded into one | KEEP | one `ActorAttachmentSlotView`; offsets checked against `ActorAttachment_UpdateFollowingOffset`'s asm (offset 0x1C, action 0x33, followActor 0x134) |
| `Terrain_AreCellsConnected` | KEEP (left) | four gotos, `hard`, counted |
| `SCENE_ACTOR_STATE_CONTROL_ONLY` (33 sites) | KEEP AND FIX | all 33 were the state argument of `SceneActorTerrain_EnterState`. "Every control-only entry" was not true: 14 more through `Chase_SetState` / `MonsterInit_SetState`, and 33 active / withdrawn literals, were numbers. Named (47 sites, 30 files) |
| Camera shake / quake members | TRUE (measured) | below |
| `Camera_SetFollowFromScript` | WRONG -> `Camera_SetQuakeFromScript` | it is script command CAEE, the quake (native name `Camera_Quake`) |
| `Route_GetCurrentPointWait` | TRUE (measured) | plus `nodeAndFacing` -> `waitAndFacing`, cursor `unknown3` -> `waitTimer`, NPC `nodeId` -> `pointWait`, `Path_GetPointNodeId(ById)` -> `Path_GetPointWait(ById)`: the NPC reader counts the same byte down |
| attachment `followMode` | RENAME -> `inUse` | 1 from creation to release, cleared with the `occupiedMask` bit; `IsUnavailable` tests it; it only indexes the NoOp / UpdateFollowingOffset handlers. No follow "mode" exists |
| attachment `update` (older name) | WRONG -> `ownerId` | it holds the owner's body id, the key `ReleaseResource` matches (measured) |
| attachment `height.*`, `heightDrift` | KEEP AND FIX | members right; the comment had the direction backwards. `ActorAttachment_TickDescendingSprite` -> `_TickRisingSprite`, `_TickAscendingSprite` -> `_TickSinkingSprite` |
| `spriteLinked` | TRUE (measured 1 while drawn) | |
| pooled `S` keyword names | KEEP, unmeasurable | argument order matches `Collider_SetAttackProperties` / `_SetBodyProperties`; no `chara` command creates this controller (`Actor_CreateControllerFromScript` has no script user), so the keyword is never read in play |
| `...RewardFlags` (`InitExternalAttackWithRewardFlags`, pooled, `fieldA4` comment) | KEEP, weak | follows the tree's `ContactCollider.statRewardFlags`; its readers make it the attack-kind / weakness bits (swing 1, spin 0x10, barrier breaker 0x200; the damage formula's weakness). Tree-wide rename (40 files) left for a collision lane |
| `flags868` bit 0x10 | measured, unnamed | set by script `scene_set_mode` (proc 864, `4 | mode`) in sixteen scenes with mode 16; `flags868` = 0x34 in scene 3955, 0x2C in 4006. Effects (all readers): ramps refuse 0x80 cells, a monster on one takes a hit of its full health, the player's recoil may not push onto one. What the cells are is still open |
| Linter | TRUE | `concessions.py --no-compiler src/scene include/scene`: 850 warnings, same kinds, before (worker's base) and after (this branch); no warning disappeared. The review's own rename of two `zero`/`one` locals hid their const-local warnings and was reverted |
| `scene.md` | KEEP AND FIX | document test below |

## Measured (harness `probemem`, states from `tools/mgba/scenario.lua`, `build/rv2/`)

* **Quake**: scene 4408, `call 4412` (a door-opening cutscene: CAEE `-w 32 -f 16`, then
  `-w 32 -f 15 -N 1`), probe on `Camera_UpdateShake`. Frame 4442 `quakeActive` 1, target 32,
  `quakeRampFrames` 16 -> 0 while `quakeStrength` 0, 1, 2, 4 ... 32; `shakeOffsetX/Z` in
  -11..+15. Frame 4602 `quakeStopsAtTarget` 1, ramp 15 -> 0, frame 4617 every member 0.
* **Route wait**: scene 4006 entrance 7, `call 1521 13095 3 0 4 -1` (a hound on path 0),
  probes on `Route_GetCurrentPointWait` (+ the point it reads) and `Route_AdvancePoint`.
  Points of wait 0x3C: `waitTimer` 1 .. 0x3D, then advance (11 advances, all at 0x3D); a
  point of wait 0 advances after one frame. Caller `SceneActorRoute_UpdateTriggeredWaitPhase`.
* **Attachments**: same state; 17 `ActorAttachment_CreateSpriteSlot` calls (owner ids
  0x331D, 0x331E, 0x3327), `inUse` 1 in all 460 follow updates; the alert mark's `current`
  591 -> 616 -> 641 -> 646 (= anchor 256 + rest 390) and screenshots show it popping up.
* **flags868**: `peek` of `gGameState + 0x868` in four saved states.

## Ten functions that moved to clean, read

Clean to a person: `Actor_InitHitSensor`, `Camera_ClampDiagonalPosition` (reuses `diagonal`
for the second sum), `Camera_SetCenteredBounds`, `CameraFollow_ConvertDistanceScale`,
`SceneStimulus_FindOverlap`, `Actor_SetSpriteDepthOffsets`, `ActorAttachment_ReleaseAll`
(`Memory_Clear(slot, 0x138)` and `slotId = 0xFF` are small blemishes),
`ActorAttachment_CreateSpriteSlot` (after `ownerId`). Shed a token only:
* `SceneActorPlacement_ShowActor` (minor -> clean by `s` -> `actor`): still `u32 zero = 1;
  zero &= flags;`. The linter warns (const-local) but the census calls the function clean
  even with lint: a census blind spot. Bit 0 of `behaviorFlags` is "suspended", bit 1 "hidden".
* `ActorAttachment_TickRemoval`: reads the random table through `RANDOM_TABLE_ADDR`.

## The worker's three "could not" items

All visible and counted, no workaround: `SceneActorChase_InstallControl`'s `u32 mask = ~1`
(linter `literal-local`, with a comment on why); `Terrain_AreCellsConnected` (census hard,
four gotos); `Camera_SetIsometricOffset` (census hard: `*(u32 *)&in = b` and `a`, `b`, `t`,
`o`).

## Document test (haiku, `scene.md` + `src/scene` + `include/scene` only)

1. Script rumble ramp/hold/stop (CAEE, `Camera_SetQuake`, `-f 0 -N 1`).
2. Offset at strength 32 (-16..+15, `Camera_UpdateShake`, one frame).
3. Route wait (byte 4 low, wait + 1 frames, wait phases, `AdvanceActorPoint`).
4. Past the last point (wraps to 0, `waitTimer` reset).
5. `Terrain_AreCellsConnected` first tests (flag mask 1 / limit 100; kind 4: mask 2 / 0x80).
6. `flags868` bit 0x10 (three effects; `scene_set_mode` 16).
7. End of a hit reaction (`onReaction` kind 0x12, state 3 `CONTROL_ONLY`, 0x1000000, 0x9C9).
8. Attachment liveness (`inUse`/`followMode`, handler index).

| | Score | Misses |
|---|---|---|
| Before (worker's doc and source) | 7 / 8 | Q2 range hedged (formula not in the doc); Q3 counter named `unknown3`, doc said "second byte" and "not measured"; Q6 could not confirm the monster effect and found no setter; Q1 answered despite the "camera follow" name |
| After (fresh agent) | 8 / 8 | Q6's setter only from the doc (scripts are outside its sources); it found two stale function names and one missed step in the doc, fixed |

## What remains

* `struct PlayerSceneBody` vs `struct Player` (embed `SceneActorBody` at 0x24; player lane).
* `ContactCollider.statRewardFlags` and every `rewardFlags` are attack-kind bits (collision lane).
* `flags868` bit 0x10's cells: what they are in the game (watch a monster die on one in 3955).
* The census does not count `const-local` (`zero = 1`) as a finding.
* `SceneActorReaction_ResolveDamage` still reads as `flags2D4` / `flags2CC` and a one-member
  `struct { s16 *field; } healthOwner`.

## Checks

`nice -n 10 make -j4`: `build/boktai3.gba: OK` after the last code change.
`tools/test_all.py`: all test directories passed. `tools/portcov/judged.py --check` passes.
