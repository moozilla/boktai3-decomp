# Coverage frontier by expected gain, sixth staged pass, 2026-12-06

Tags: #port #coverage #scripts #bosses

Continues [the fifth pass](staged-frontier-5_2026-12-06.md) on branch `claude/wk-stage7`
(`origin/main` plus `claude/wk-stage6`). Verification as before: `nice -n 15
build/venv/bin/python tools/portcov/rebuild.py -j3 --entry-only --only 'REGEX'` (port pass,
strict `portcov-v3` ROM match through the close, the enforced controls, credit), new credit
counted with `stage_gain.py` against the committed `coverage/ledger.tsv` (`aa689f1fb3`).

Every recipe of this pass is **staged on both** (`runblock`); none is ordinary play. Tools:
`stage_recipe.py` takes a spec `time` (the recipe's RTC start); new observer
`staged-route-npc-v1` (the scene actor manager's newest actor: command and animation state,
callback, x/z, phase cooldown, ticks; the manager's minute-changed flag, hour, minute, weather).

## Recipes (measured)

One combined run of this pass's nine recipes with the fifth pass's nine
(`--only '^auto/staged-(npc-|otenko-motion-phases$|armor-|ratatosk-scene|nidhoggr-cutscene|vanargand-head-modes)'`):
all 18 port pass, ROM match through the close, credited. **206 newly credited, all in C
progress and all unentered before**: 117 attributed to the fifth pass's recipes (as in its
note), **89 to this pass's**.

| Recipe | Start | Staged | Outcome | New credit |
|---|---|---|---|---:|
| `staged-npc-story-route` | bank 0047 (Pirate Island 4587, coffin room), time 12:05 | 286F (the room has no scene actor manager), then two story characters placed with 8EA3 `-i 2 -r 0,0,0` on HP route 0 (five kind-1 points, node count 180) | `staged-route-npc-v1`: character A path wait (7) -> schedule (13, NavigationStep) -> window wait (14) -> path resume (15, RouteWalk) -> 7, then walk (9, PathFollow); B turn (8) -> tether reaction (12, NavigationWalk to its `-h` destination) -> 14 with cooldown 1800 -> 15 at poll 3479 | 16 |
| `staged-armor-t11-knight` | bank 0063 (Dual Armor room 5846) | procedure 1639 (the Black Knight, `-t 11`, boss-rush arguments), `mesg E5DC 2`, `mesg E5DC 0`, then sword swings round the eight directions | projection actor list (Armor type 0x8000000B, HP) | 27 |
| `staged-armor-t9-frost` | bank 0031 | procedure 1637 (second-loop Frost, `-t 9`) | the same | 7 (10 alone) |
| `staged-armor-scene-commands` | bank 0031 | 286F, first-loop Frost (1636), `mesg 2`, then DDD0 kind-3 commands 1, 13, 14, 12, 3, 15 (Armor_ApplySceneCommands) | the same | 5 |
| `staged-armor-t5-cloud` | bank 0043 | procedure 1633 (second-loop Cloud, `-t 5`) | the same | 3 |
| `staged-armor-t13-dual` | bank 0063 | procedure 7698 (second-loop Dual, `-t 13`) | the same | 2 |
| `staged-armor-t7-flame` | bank 0040 | procedure 1635 (second-loop Flame, `-t 7`) | the same | 0 (its decision credited through t13) |
| `staged-ratatosk-scene-commands` | bank 0063 | 286F, the cutscene Ratatosk (`chara 1E93 NAME -i 1 -D 0 -d 0 -p`, as procedure 1686), then 34 DDD0 kind-4 commands (Ratatosk_DispatchSceneCommands: every case) | the same | 27 |
| `staged-nidhoggr-cutscene-commands` | bank 0063 | 286F, the cutscene Nidhoggr (24E1), commands 33-36 and 0 | the same | 1 (`Nidhoggr_UpdateLeftwardExit`) |
| `staged-vanargand-head-modes` | bank 0084, prefix `vanargand-head-ending-outcome`@2600 | D826 `-i 0`, `-i 1`, `-i 0` (no shipped caller; shipped heads use `-i 1`) | the same | 1 (the setter) |

### How the Armor variants are reached

`chara アーマー NAME -t T` sets the Armor kind (`bB38`, `Armor_DispatchTypeUpdate` table
`0824F0CC`). Shipped procedures (header numbers; calls are one more): 1627 -t 0 Bronze, 1628 -t 1
Iron, 1629 -t 2 Earth, 1630 -t 3, 1631 -t 4 Cloud, 1632 -t 5, 1633 -t 6 Flame, 1634 -t 7, 1635 -t 8
Frost, 1636 -t 9, 1637 -t 12 Dual, 7697 -t 13, 1638 -t 11 the Black Knight. The odd kinds 3, 5,
7, 9 and 13 are the second-loop variants: 1629/1631/1633/1635/1637 call them when procedure 7698
returns 1 (`gs[0x59e]` odd and `gs[0x5ac] != 8`), and the boss-rush list (procedure 6464) calls
them directly; that list's arguments are used here. The Black Knight appears in the optional
scene 6260 while `r708[0x6f] < 4` (procedure 3326); no bank save is there, so it is placed in the
Dual Armor room. No shipped script creates kind 10 (`Armor_UpdateAlignedStrikeDecision`).
A placed Armor does nothing until its room's script sends `mesg NAME 2` (intro pose) and
`mesg NAME 0` (clears flag 0x8000; `sub_0818A820` then runs the kind's decision). While 0x8000
holds, its kind-3 scene messages (DDD0 `-k 3`, which needs the scene actor manager) select
behaviors 0x2A (command 1), 0x2B (13) and 0x2D (14).

## Findings (for the differences lane)

* **Armor decaying velocity shifts by 32 or more (port differs from ROM).**
  `ActorController_UpdateDecayingVelocity` (`src/monsters/armor/actor_controller_transitions.c`)
  computes `20 >> (actor->actionCounter >> 1)`. Once `actionCounter >= 64` the shift count is
  32 or more: the ARM register shift gives 0, wasm masks the count to 5 bits. The first
  differing poll is a 20-unit Armor x difference: `staged-armor-t5-cloud` (full fight) at
  poll 2604, port x 2150 vs ROM 2130 (z 2131, HP 1515 equal); `staged-armor-t11-knight` at poll
  3016, port x 1706 vs ROM 1726 (z 2748). Both runs enter the function (t5 first at poll 2540,
  t11 at 2952) shortly before the difference; the four variants that never enter it match. The
  cause is read from the code and the size of the difference (exactly the 20 of the formula),
  not traced instruction by instruction. Shipped path: kinds 5 (Cloud second loop) and 11 (Black
  Knight) through `Armor_UpdateFacingActionSequence`. Candidate fix: a `UBFIX` that writes the
  ARM result (0 for shifts of 32 or more), or the port's shift semantics. The committed t5 and
  t11 recipes close before the difference (polls 2596 and 3008).
* **The harness clock does not run.** With `time` 12:05:00 the manager reads hour 12, minute 5
  for the whole run (3,800 polls checked); with 12:00:00, minute 0. `minuteChanged` is set only
  at the scene actor manager's first update (previous minute 0). So the route schedule state
  (13) is reachable only for a character whose tick count is 0 at that update: created in the
  same block as the manager. Real play would pass minute boundaries; the ledger never does.
* Not reached, no recipe: the boss-rush Vanargand (procedure 6436, `-D 2 -m 1`) placed in bank
  0063 enters nothing new (no arena); Roaming Objects (F41A, 80E2; no shipped creator) created
  beside Black Django after `pilot-lifeless-town-iron-armor`@6400 with B taps: no grab, nothing
  new (the objects are not in the projection; whether the grab ever reached them was not
  checked); the second-loop Earth Armor (procedure 1631) adds nothing over the first loop.

## What is left in the groups worked

* Story-character tables: 1 each (`SceneCharacter_SetWalkTargetToCurrentPosition`,
  `Actor_UpdateKindFourEntryFiveFlagsSix`); state 11 (`UpdateTetherReactionState`, animation 10
  `Actor_OnTimedIdleUpdate`) has no setter.
* Armor (E043): 33 of 51 credited, 18 left: paired projectiles (behavior 7), behaviors 23, 25,
  26, 29, 41 (white fade), the inverse-flag decisions (kinds 14/15 of the table, no shipped `-t`),
  kind 10, and the Black Knight's part spin, travel and wave-return motions (a longer knight fight
  than the 800 frames that fit before the shift difference).
* Ratatosk (1E93): 26 of 40, 14 left: the fight's damage reactions (`ApplyDamageReaction`,
  `OnOuterCollision`, directional reaction and recovery), timed states 16/17, the state-28
  command and the animated particle; they need hits in the real fight (pilot).
* Nidhoggr (B06E): 1 of 35. The one-shot part animations 2F-3A, 15, 18-28 are not selected by
  the cutscene commands; they come from the fight's part motion (`Nidhoggr_UpdatePartMotion`).
* Vanargand (7C56): 0 of 41 (pair attacks, defeat sequence: the deep bank 0070 fight); Vanargand
  head (5856): 16 left, D826 mode 0 enters only the setter.

## Not attempted this pass

Item 3 of the hand-off beyond the Roaming Object probe: the port-only link panels and Mimic
contacts, the Otenko release branch (partner flag 16), the script selector flags.

## Next

1. Pilot play (ordinary evidence) of the deep fights: bank 0070 Vanargand to its defeat
   (41 + the head), bank 0045 Nidhoggr form 2 (34 part animations), bank 0064 Ratatosk with hits
   (14), a longer Black Knight fight once the shift difference is fixed in the port.
2. The decaying-velocity shift fix (differences lane), then re-extend t5 and t11 to full fights.
3. Item 3 above, then the ranking of `staged-frontier-4`.
