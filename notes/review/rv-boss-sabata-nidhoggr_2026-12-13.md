# Review: Sabata and Nidhoggr boss lane (rv-boss-sabata-nidhoggr), 2026-12-13

Branch `claude/wk-rv-boss-sabata-nidhoggr`, from `claude/wk-boss-sabata-nidhoggr` (worker's
note: `notes/boss-sabata-nidhoggr_2026-12-13.md`). origin/main (batch 157, Vanargand) merged
first; the only conflict was `docs/INDEX.md` (both rows kept). Every touched unit matches,
and the combined ROM builds (`build/boktai3.gba: OK`).

## Verdicts

| Item | Verdict | Why |
|---|---|---|
| Folded `struct Sabata` (0xC68, `SabataAttackActor` and the owner wrapper folded in) | KEEP | Offsets agree with every reader in `src/` (the units match) and with the emulator: stageHealth 0x274, the step bytes 0x4E0-0x4EB, height 0x468, impactCount 0x473, lastSeen 0x478, movementTarget 0xC20, stageScripts 0xC60, defense 0x176. The reactions and `Sabata_ApplyPendingDamage` still read the base as `struct StateActor`; its offsets agree. |
| `enum SabataMove` | KEEP AND FIX | FLINCH was the Dark Fang bite: renamed BITTEN (below). Other moves measured TRUE. |
| `enum SabataStep`, `SabataStepOutcome`, `SabataControllerMode`, movement modes | KEEP AND FIX | Measured TRUE; the RETREAT comment ("away from his facing") was WRONG: he retreats from the contact (`hitDirection + 128`). |
| `enum SabataReaction` | KEEP AND FIX | FLINCH renamed BITTEN. |
| Dispatch tables (Sabata 8, duel 8) | KEEP AND FIX | Renamed after their enums (`sSabataMoves`, `sSabataSteps`, ..., `sNidhoggrDuelMoves`, ...). |
| `enum NidhoggrDuelMove/Step/Reaction/ScriptStep` | KEEP AND FIX | FLINCH and KNOCKBACK were the Dark Fang bite and release: BITTEN, RELEASED. |
| Duel `stage`/`counter` (0x17F/0x180) | RENAME | Read only by the orb attack and the defeat as the move's own phase and frame count: `movePhase`, `moveFrames`. |
| Dragon `dead[9]` (0x7255) | RENAME | Not a defeat latch: each part's attack-sequence step (0-9), reset to 0 when the part dies. `partSequence`. |
| Dragon `mode` literals | KEEP AND FIX | Added `enum NidhoggrBehavior` (19 entries); 57 literals replaced. |
| 151 function renames | KEEP | Numbered names replaced by readable ones; the ones measured agree. |
| `field-address` +27 in `Sabata_SelectStep` | KEEP | Steering made visible (below). |
| `SabataMove_HitRecoil` unused | KEEP (cataloged) | BUGS D49. |
| `docs/bosses/sabata.md` | KEEP AND FIX | Selector rules, damage hook path, Dark Fang, defeat order corrected. |
| `docs/bosses/nidhoggr.md` | KEEP AND FIX | Behavior list was 17 items "in table order" for a 19-entry table; rewritten as a table with the measured flow. |

## Names measured (emulator, `build/emu/harness`)

Runs: pilot-sabata-defeat (save 0033, 6832 ticks; the outcome reproduces: hp 402 at stage 1→2,
then defeat), pilot-sabata-dark-fang, reachability-sabata-summon-sequence, pilot-sabata-ice-lanes,
pilot-nidhoggr-duel, bank0046-nidhoggr-duel, pilot-nidhoggr-duel-body,
nidhoggr-duel-exchange-outcome, pilot-nidhoggr-duel-burst-bite, pilot-nidhoggr-full-battle
(save 0045, 8417 ticks). Dumps: the boss task by destroy callback (Sabata list 9 0817FDA0,
duel list 8 0802BF88, dragon list 8 0819744C) and the player.

| Name | Verdict | Evidence |
|---|---|---|
| `SABATA_MOVE_FLINCH`, `SABATA_REACTION_FLINCH`, `SabataMove/Reaction_Flinch` | RENAME → `BITTEN` | Dark Fang run: kind 0 of `Sabata_OnDamage`, 164 frames held, hp 1612→1032; hits while bitten do not count toward the knockback. |
| `NIDHOGGR_DUEL_*_FLINCH` | RENAME → `BITTEN` | Held bite, hp 1198→1039, the duel does not move. |
| `NIDHOGGR_DUEL_*_KNOCKBACK` | RENAME → `RELEASED` | Kind 2 (player lets go); 20-frame animation, then a 30-frame wait; no knockback motion. |
| `SABATA_MOVE_KNOCKBACK`, `REACTION_KNOCKBACK(_RELOCATE)` | TRUE | Height 300, lands, ~115 units slide; release (kind 2) uses `_KNOCKBACK`, threshold/three hits `_RELOCATE`. |
| `SABATA_STEP_SHOOT` | TRUE | impactCount 0→3, three shots. |
| `SABATA_STEP_SPIN_ATTACK` | TRUE | Dash to a point beside the player, then spin. |
| `SABATA_STEP_ALERT` | TRUE | Emote; quickTurn 1, quickTurnTimer 600. |
| `SABATA_STEP_SEARCH` | TRUE | movementTarget = lastSeenPlayerPosition. |
| `SABATA_STEP_RETREAT` | TRUE, comment WRONG | After frontal contact; `FindClearPointAround(hitDirection + 128)`. |
| `SABATA_STEP_LAY_HAZARDS`, `FROST`, `DAZED` | TRUE | Stage 1; a hit in FROST sets HURT_DURING_FROST, then DAZED. |
| `SABATA_STEP_SUMMON` | TRUE | Stage 2 summon run. |
| `SABATA_MOVE_DASH` | TRUE | 15 ticks each. |
| `SABATA_SCRIPT_STAGE/TURN/CHARGE/END_CHARGE` | TRUE | Stage script (moves STAND, TURN). |
| `NIDHOGGR_DUEL_MOVE_STAGGER`, `staggerThreshold` | TRUE | Saber 127/hit, threshold 194: stagger on the second hit; next wait 30, `counterAttack` 1. |
| `NIDHOGGR_DUEL_STEP_BOMB`, `projectileDamage` | TRUE | Player life drops 15/34 per bomb. |
| `hitInvulnerableFrames` | TRUE | 14 frames after a hit. |
| Dragon `mode` 0-6, 12, 17 | TRUE | Full battle: 0,1,2 (5 parts),3,4 (9 parts),5,6 (groups 2535→73),12,17, then the task ends. |
| `dead[9]` | RENAME → `partSequence` | Steps 2-9 run while the part keeps its hp; a part reaching 0 hp resets to 0. |

Not observed (left as read): `SABATA_STEP_STAGGER`, `INVESTIGATE`, `LOOK_AROUND`, the
STIMULUS outcome, `EMOTE_2`; the duel's ORB attack; dragon behaviors 10, 11, 13-16, 18.

## Linter: the 27 `field-address` warnings (item 3)

Claim TRUE. origin/main's `Sabata_SelectCombatAction` reached the same byte through
`IndexAddress()` returning `&bytes->index` inside nested `struct DecisionBytes` in
`union DecisionControl` (plus `ThresholdAddress`, `SummonAddress`): the same steering, hidden
from the linter. Keeping it visible is right.

Concessions, `src/` and `include/` of both bosses: main 0 errors / 192 warnings; worker 0 / 219
(field-address 17→44, the only change in kind counts); review 0 / 219. No warning disappeared
except by rename of the same line.

Bounded matchsearch for a direct `sabata->stepOutcome` read (about an hour). The ROM loads
`ldr r0,=0x4EB; add r0,r8` in every case and keeps the address in r7 for the final store.

| Variant | Result |
|---|---|
| v1: `q->stepOutcome` read directly in each case | 67 hunks |
| v2: one `outcome` read before the switch | 94 hunks |
| v3: function-top `u8 *outcome_p` | 67 hunks |
| v5: no `q` alias, direct reads | 67+ hunks |
| v6: nested `struct { done, last, stage, outcome } step` (base form MATCHES), direct read | 67 hunks |
| v9: `union { u32 word; struct b; }` like main, direct read | 67 hunks |

Not landed; the helper stays, visible.

## Readability (tools/readability.py, `--class all`)

Sabata clean/fair/poor 42/41/24 → 68/27/12; Nidhoggr 111/143/38 → 120/135/37 (worker's
numbers reproduced). Ten "→clean" functions read: `Sabata_CanBeStaggered` (raw 2, 10, 4:
fixed with enums), `SabataReaction_Defeat` (raw 13, junk comment: fixed),
`Sabata_StartRequestedMove`, `Sabata_CreateFromScript`, `Sabata_ShakeCamera`,
`Sabata_TakeFrontalContact`, `Sabata_ShowEmote` (raw sound ids), `Sabata_ResetPalette` (raw 0x34),
`SabataMove_Turn` (stale comments: fixed), `SabataMove_Dazed` (raw flags/sounds). The Nidhoggr
"→clean" ones are renames of numbered names.

## Document test

Eight questions per boss, answers verified against the code and the runs. Haiku read only the
doc and the boss's `src/` and `include/` directories.

Sabata: (1) stage 0→1 trigger and first step; (2) the selector and its inputs; (3) PATROL sees
the player: next step and after; (4) sunlight damage, rate, where; (5) Dark Fang bite and
release; (6) every knockback cause; (7) defeat in order; (8) where to change the dash.
Before 6.5/8 (Q5 "cannot tell"; Q6 could not name the caller of kind 2; it also found the doc's
PATROL rule and damage-hook path wrong). After 8/8.

Nidhoggr: (1) duel next-attack rules; (2) stagger cause, threshold source, aftermath; (3) Dark
Fang bite and release; (4) bomb damage source; (5) the dragon's behavior member, table size,
writer; (6) never-selected behaviors; (7) the array at 0x7255; (8) life 0 on a part hit.
Before 7/8 (Q3 "cannot tell"; Q5 and Q7 answered from the code against the doc's 17-item list
and the header's "defeated latch"). After 8/8 (it noted RELEASED's 20 frames are the
animation's; the doc now says so).

## Other fixes

* BUGS D49 `SabataMove_HitRecoil` (0817E424): no `bl`, no pointer word in the ROM. D27 stale
  names fixed. D45 now notes behaviors 8 and 9 are never selected either.
* `tools/pilot/observe.mjs` read the deleted `struct SabataActorState` and
  `struct GridAttackActor` (already broken on main): now `struct Sabata` / `struct NidhoggrDuel`.

## What remains unreadable / for the Fable

* `Sabata_SelectStep`'s `OutcomeAddress` helper (27 field-address warnings): needs a form that
  keeps 0x4EB as a per-case `ldr`+`add` with the address in r7.
* `NidhoggrDuel_OffsetCoordinate(volatile s16 *coordinate, ...)` in `duel.c` (pre-existing on
  main); the linter does not count a volatile parameter.
* `NidhoggrDuel_ApplyPendingDamage` keeps a "transform base live" alias comment (steering).
* The dragon's per-part `flags[9]`, `optionD/E/S`, `timer2`; Sabata's `unknown*` members.
* `tools/pilot/probes/nidhoggr-*.mjs` still read `struct GridAttackActor` with old member names
  (pre-existing; probes, not run by tests).
* Raw sound ids and animation numbers throughout both bosses (literal-param 114, literal-local 56).
