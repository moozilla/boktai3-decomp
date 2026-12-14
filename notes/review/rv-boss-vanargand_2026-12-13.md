# Review rv-boss-vanargand: the Vanargand body and head, 2026-12-13

Tags: #review #readability #bosses #vanargand #structs

Independent review of `claude/wk-boss-vanargand` (notes/boss-vanargand_2026-12-13.md). Fixes are
on `claude/wk-rv-boss-vanargand`, made from that branch with origin/main (batch 156, the shared
`struct BossActor`) merged in: one `tools/docindex.py` glob change kept (main's), the doc renamed
to `docs/bosses/vanargand.md`. Every unit of `src/bosses/vanargand` matches (302 units,
`tools/check.py`), `make` ends `build/boktai3.gba: OK`, agbcc warnings in the slice unchanged (70).

## Verdicts

| Item | Verdict | Notes |
|---|---|---|
| Body 0x000-0x174 (`struct Task` + `SceneActorBody` + a member-by-member copy) | KEEP AND FIX | replaced by `struct BossActor base`; every access rewritten from the compiler's "no member" errors, so no access was guessed; all units match without a cast |
| Head `struct DepartureActor` 0x000-0x174 | KEEP AND FIX | also `struct BossActor base`; the head's names were the base's members under other names (below); two raw array reads (`unknownA0[1]`, `unknownA8[2]`) are `base.unkA1`, `base.actionAnimation`; the damage hook is typed (`VanargandHead_IgnoreResponse` returns u8, installed with `BossActor_SetDamageHook`) |
| `VanargandBackdrop` (0x174), `VanargandHeadSprite` (0x18C), `PositionedArc` (0x2D0) | KEEP | offsets agree with `Vanargand_Init`, `Vanargand_UpdatePresentation`, `PositionedEffect_UpdateVectors`, the charge beam (not cited by the worker) |
| The folded views | KEEP AND FIX | one second view was left: `VanargandAnimationParts`/`VanargandSprite` in `Vanargand_UpdateChargeBeam` were `VanargandHeadSprite` again, its `side` the `backdropFade.paletteSet` the same function already read by name; folded, matches. `VanargandChargeSprite.sequence` is a `struct DisplaySequenceState` |
| `enum VanargandState` | KEEP AND FIX | renamed `enum VanargandMove` (`VANARGAND_MOVE_*`) with `Vanargand_RequestMove`, `_EnterMove`, `_StartRequestedMove`, `_RunMove`, `sVanargandMoveHandlers`: the base calls these moves; FLINCH renamed (below) |
| `VanargandActionMode`, `VanargandFightPhase`, `VanargandAttack`, `VanargandScriptPhase` | KEEP | every fight step, attack choice and row checked in a replay (below) |
| `VanargandReactionPhase` | KEEP AND FIX | FLINCH -> BITTEN |
| `VanargandFlags` | KEEP AND FIX | MOVE_ARRIVED -> PLAYER_CAUGHT; STAGGER comment widened (also set by the hit leap and knockback) |
| Move-handler names (`UpdateChargeSequence`, `UpdateSweepingProjectileAttack`, ...) | RENAME | named for their moves: `Vanargand_UpdateChargeBeam`, `_UpdateVolley`, `_UpdateAlternateSlam`, `_UpdateDescend`, `_UpdateReturnMid`, `_UpdateReleasePlayer`, `_UpdateDrain`, `_UpdateDash`, `_UpdateDefeat`, `_UpdateBitten`, `VanargandAction_Bitten` |
| The other ~85 function renames | KEEP | spot-checked against the replay and the tables |
| Half action flag 0x10 "grabbing" | TRUE (measured) | `VanargandPair_FindGrabbingHalf` comment records it |
| Renames carried into `docs/BUGS.md`, `gcl/names/frame.csv`, pilot and port-coverage files | KEEP | mine follow the same way; `tools/portcov/judged.py --check` passes; the function addresses credited in `outcome_judged.json` and `outcome_audit_c.json` are identical to origin/main (2,143 each, compared by address) |
| `tools/pilot/observe.mjs` | FIX | reads the base (`a.base.health`, `actionFlags`, `actionState`, `actionCallback`); `a.mode` did not exist, now `a.base.actionMode` |
| `docs/bosses/vanargand.md` | KEEP AND FIX | rewritten in the base's vocabulary; six wrong claims fixed (below); document test 6 -> 8 of 8 |
| Census numbers (115/175/83 -> 212/108/53) and linter (240 warnings, 0 errors in the slice) | KEEP, confirmed | no warning disappeared: the per-kind and per-text diff only shows literals respelled as flag names |

## The head, member by member

`stateTimer` -> `callbackFrame`; `actorFlags` -> `actionFlags`; `phase`/`phaseTimer` ->
`reactionPhase`/`reactionTimer`; `state, substate, statePhase` (0xAC) -> `actionMode,
actionIndex, actionPhase`; `finished` -> `actionFinished`; `stateEntered` (0xB0) -> `actionEnter`;
`entered` (0xB1) -> `actionChanged`; `motionMode` (0xB3, script keyword `i`) -> `locked`, the
base's cutscene-instance flag (the head starts in step 5 when it is 0); `motionRequest`/
`effectRequest` (0xBC/0xC0, cleared each frame) -> `hitStatRewardFlags`/`hitReactionFlags`;
`stateCounter` -> `actionTimer`; `ticks` -> `effectTimer`; `callback` -> `actionCallback`;
`response` -> `actionTryUpdate`; `messageType` -> `savedFacing`; `messages` (an event receiver at
0x118) -> `base.messages.queue`. The head keeps `struct StateActor *` handlers, as the Count does.

## Names measured in the emulator

Bank 0070. The recipes `pilot-vanargand-defeat` (the whole fight, 20,543 polls, ends with health
-94 as the recipe's outcome says) and `bank0070-vanargand-drain` were turned into harness scripts
(one `holdt` per poll run, `tick 08219B24`), with a `tickdump` of the body (via `gSceneComposite`,
0x5D0 bytes), both halves (0x440), the player's life and the player every tick. Scripts in
`build/rv/` (not committed: `mkscript.py`, `timeline.py`, `moves.py`, `halfflags.py`).

| Name | Verdict | Evidence |
|---|---|---|
| `VANARGAND_MOVE_GRAB_AND_CARRY`, `FIGHT_GRAB` | TRUE | drain run: half 0 reaches the player (t2652), player status 0x4000 -> 0x5101 (held), carried, then drain |
| `VANARGAND_MOVE_DRAIN` | TRUE | five pulses of 56: player 336 -> 56, body 6431 -> 6711; the body heals by what the player loses (doc and comment added) |
| `VANARGAND_MOVE_RELEASE_PLAYER` | TRUE | player status back to 0x44001 at its end |
| half flag 0x10 (`VanargandPair_FindGrabbingHalf`) | TRUE | set the frame the half got the player; never set in the two missed grabs of the defeat run |
| `VANARGAND_FLAG_MOVE_ARRIVED` | RENAME `VANARGAND_FLAG_PLAYER_CAUGHT` | only the grab sets it, only after a catch; `VanargandAction_Grab` reads it to start the drain |
| `VANARGAND_MOVE_FLINCH`, `REACT_FLINCH` | RENAME `BITTEN` | `Vanargand_OnDamage` is the target-registry callback; kind 0 is `PLAYER_GRAB_BITE` (Dark Fang), kind 2 the release (`Player_UpdateGrabMotion`); measured: held still 164 frames, then the release |
| `VANARGAND_MOVE_KNOCKBACK` | TRUE | thrown about 340 units on the release |
| `VANARGAND_MOVE_DESCEND`, `RISE`, `lowered` | TRUE | y 768 -> 256 to (1024, 1024) and `lowered` 0 -> 1; back to (640, 768, 640), 1 -> 0 |
| `VANARGAND_MOVE_DASH` | TRUE | about 600 units along the ground in 110 frames, only with no arms |
| `VANARGAND_MOVE_HIT_LEAP`, `FLAG_PART_LEAP`, `REACT_PART_LEAP` | TRUE | `part.breaks` +1 at each (7 in the defeat run), health -688 each, the body goes back to (640, 768, 640) |
| `VANARGAND_MOVE_CHARGE_BEAM`, `FLAG_SHOW_CHARGE` | TRUE | 450 frames, 0x80000 set throughout |
| `VANARGAND_MOVE_RETURN_MID` | TRUE | to (768, 512, 768) |
| `VANARGAND_MOVE_LONG_HOLD` | TRUE (neutral) | 303 frames still, animation paused, no damage |
| `healthLevel` | TRUE | 1 -> 2 at 59.9 % health, 2 -> 3 at 33.2 % |
| `VANARGAND_ATTACK_*`, `FIGHT_*`, rows 9, 10, 11 | TRUE | every choice -> step pair in the timeline agrees with `VanargandAttack_Start` |
| stagger, stagger leap, recover, shockwave, stage events | not observed | accumulated damage peaked at 1,619 of 2,024 |

## The document test

Questions (answers verified from the code and the replay): (1) what tests, before each fight
step, for a reaction, in order; (2) which functions pick the next attack and from what table and
inputs; (3) the drain: amount, source, pulses, effect on the boss; (4) defeat, in order; (5) where
to change the dash's speed and wind-up; (6) the shared bytes, their name, the member holding the
running move; (7) `Vanargand_OnDamage`: caller, kinds, meaning, response; (8) a part break, from
damage to the next fight step.

* **Before** (worker's doc and code, fresh haiku): 6 of 8. Q3 half (could not tell the sign or
  the pulse count), Q5 half (could not tell what track mode 3 does), Q7 wrong (read the kinds as
  ordinary hits; could not tell what sends kind 2). It also found four doc errors: the damage hook
  is not the damage callback, the defeat track rises, kind 1 was missing, the interrupts run every
  fight frame. I found two more: reaction 0 plays the hit leap, not the stagger leap; `variant` 0
  turns the grab and the dash into a side strike.
* **After** (this branch, a second fresh haiku): 8 of 8. It flagged three imprecisions, fixed:
  `SceneActors_RunStateCallback` (not `Vanargand_RunMove`) clears the flags; a killing bite
  installs move 20 before the defeat move; 44 requested drain became 56 taken (now stated as not
  traced).

## Other fixes

* `Vanargand_Init` installs its hooks with `BossActor_SetDamageHook`/`SetRequestHook` instead of
  two scoped function-pointer locals (matches).
* `Vanargand_UpdateAnimationAndTargets`: a second body pointer named `base` is `center`.
* Comments from the measurements on the dash, the drain, the grabbing half and `Vanargand_OnDamage`.

## What remains unreadable

* `unkA1` (the base's 0xA1): cleared before every controller step by the body and the head; no
  writer of a nonzero value found. The worker's "modeInterrupted" had no evidence either.
* `VanargandFlags` 0x20 and 0x80, `contactForce`, `unknown592`, `unknown5BE`, the charge sprite's
  `unknown78`/`unknown88`, the head sprite's `unknown134`; the 44 -> 56 drain scaling.
* Private views: `PendingCommand` (needs an `s16 args[]` tail in `SceneEventCommand`, outside
  the slice), `VanargandCameraActor`/`ColliderActor` (no C caller, owner unknown),
  `VanargandHeadPlayer` (a `ScenePoolPlayer` read at 0x8F4), `HalfOrder`/`VanargandHalfChoices`,
  `struct Vector` in the dash.
* `VanargandHead_UpdateMotionPhase` counts as clean but keeps `self = actor` with a comment that
  the alias steers the compiler: the census cannot see that.
* The dash's track mode is the literal 3: `ORBIT_MOTION_EIGHTH` needs
  `objects/dungeon_prop/orbit_motion.h`, whose `Callback_InvokeActor` prototype conflicts with
  the file's own.
* Head handlers still take `struct StateActor *` (as the Count's do); a `BossActor`-typed set of
  the shared helpers would let them take `struct DepartureActor *`.
