# Staged frontier, pass 8 (2026-12-06)

Lane wk-stage9: the 41 functions entered without agreement, the scene particle pool, and the
near-a-save / stageable frontier ranked by gain per recipe. Branch `claude/wk-stage9`.
Every credit below is strict `portcov-v3` agreement with a reviewed closing outcome that the
first-poll, load-only and stage-omitted controls all reject; no control was weakened and the
comparison was not changed.

## Counts

C progress inventory (11,810), full rebuild under `nice -j4` after the port's ABI change, then
a warm rebuild after merging main (PR 1125's renames):

| Group | Before | After | Change |
|---|---:|---:|---:|
| Agreed in ordinary play | 7,501 | 7,559 | +58 |
| Agreed, staged on both engines only | 1,275 | 1,250 | -25 |
| **Agreed, all** | **8,776** | **8,809** | **+33** |
| Entered on the port, no agreement yet | 41 | 21 | -20 |
| Not entered: needs real play | 1,371 | 1,362 | -9 |
| Never called in the ROM | 750 | 760 | +10 (8 of them entered on the port only) |
| Not entered: near a save | 445 | 439 | -6 |
| Not entered: needs a peer or hardware | 352 | 352 | 0 |
| Not entered: stageable | 75 | 67 | -8 |

The staged-only row fell because 58 functions it held are now also agreed in ordinary play
(ordinary play takes precedence), not because any credit was lost. Against the committed
ledger, no function lost agreement (0 of 8,776) and 33 gained it. Two recipes this lane
shortened (`bank0000-otenko-tutorial-return`, `bike-shop-solar-city-loop`) no longer list
some functions among their port entries (515 and 6); each of those is still agreed through
another recipe. Ten of the twelve dead functions moved into "never called"; the other two
were already there.

## A real port-vs-ROM difference: signed narrow results through the call thunk

`staged-script-records` failed its outcome on the port: `TetherActor_GetSavedKind` (0804A400)
returned `-1` as an `s16` on the ROM (the ARM caller's `ldrsh` sign-extends, so the script
stored 255 after `+0x100`) but 65791 on the port. The port's canonical indirect-call thunk
(`port/core/abi.py` `adapter`) widened every narrow return with a zero extension, dropping the
`signext` attribute of the callee's definition. Fixed outside the comparison: `Sig` now carries
`ret_signed`, parsed from `signext` on the return, and `adapter` converts with it.
`port/tests/abi_test.py` gained a signed (`-1n`) and an unsigned (`0xffffn`) narrow-return
thunk. Every recipe whose port side reaches a signed narrow return through `port_icall` reran
in the final rebuild; none lost credit (below).

Port-only, so recorded here and not in `docs/BUGS.md`.

## Dead code: the scene particle pool (12 functions)

`tools/portcov/dead_code.py` holds reviewed dead-code groups and proves each against the ROM
on every ledger build (a failed proof stops the build): no branch or code-address load into a
member from outside the group, no 4-byte word at any byte offset outside member bodies and
group tables that points at a member, and no word outside member code that points into a group
table (0x08610808..0x08610814). The first group is the `LinearMote_Create` particle pool
(0812D7D0..): 12 functions, 8 of them entered on the port only (the old "entered without
agreement" scene-particle row) and 2 stageable. `frontier.py` classes them "never called", the
ledger's distance table counts them there ("entered on the port only"), and `tools/done.py`
leaves them out of the port gaps. Original-game dead code, so `docs/BUGS.md` D4.

## Entered without agreement (41 at the start)

| Cause | Start | Done | How |
|---|---:|---:|---|
| Scene particle pool | 8 | 8 | proven dead, moved to never called |
| Mimic and category damage | 8 | 7 | `pilot-screamer-mimic` (bank 0042: the reachability-screamer-defeat movie into 4776, then the treasure-box Mimic woken and fought under the lookahead; roomActor {type 10, id 26411}) |
| Auto recipes | 7 | 5 | closes moved before the return to the load state: `bank0000-otenko-tutorial-return` (2), `bike-shop-solar-city-loop` (1), `lane9-link-unlock-map-open` (2) |
| Link panels | 15 | 0 | left (below) |
| C281 | 2 | 0 | left (below) |
| `Ivy_OnUpdateIdle` | 1 | 0 | left (below) |

`SceneActorReaction_ApplyCategoryDamage` is the eighth Mimic-and-damage function: its caller
`SceneActorBehavior_DispatchFlaggedCategory` agrees only in `skeleton-3232-revival`, and the
Skeleton fight (`pilot-skeleton-3232-fight`, 15 strikes connected) never reached it.

## Stageable and near a save

| Recipe | Kind | New agreed | Notes |
|---|---|---:|---|
| `pilot-screamer-mimic` | pilot (prefix + lookahead) | 13 | 7 of them the entered Mimic group above |
| `staged-script-records` | staged-on-both | 5 | saved tether kind, challenge rank/score, inventory entry, link-panel value |
| `pilot-axe-3998-fight` | pilot (prefix + lookahead) | 4 | `Axe_UpdateTargetWindup/Lunge`, control-35 phase, recover timer 2 |
| `reachability-pause-status-night` | ordinary | 2 | the pause status screen at 23:00: the sun clock's night time and label |
| `time-result-dismiss` | ordinary | 2 | the time result screen dismissed with A, closing in the fade-out |
| `staged-cell-and-map-markers` | staged-on-both | 2 | `Script_TeleportToCell` (writes a cell's coordinates; moves nothing) and `MapScreen_SuppressSpecialMarkers` (new observer `staged-map-markers-v1`) |
| `pilot-skeleton-3232-fight`, `pilot-ghost-3911-fight`, `pilot-vorn-3984-fight` | pilot | 0 | agree on both engines, nothing new: their groups need specific states, not more sword hits |
| `pilot-screamer-mimic-defeat` | pilot | 0 | kept as an ordinary defeat witness |

`tools/pilot/segments/prefix-fight.mjs` is the reusable form: replay a committed ordinary ledger
recipe's movie on its bank battery until the target room, then fight one room-registry enemy
under the lookahead and review its row. The close reads `gSceneActorRegistryNode` itself, not
the pilot's living-enemy list, because a defeated actor keeps its row (health at or below zero)
for a while: the first Axe and Ghost takes reviewed "absent" where both engines still listed
the row (Axe hp -24), and the outcome failed until the segment read the registry.

Lag-VBlank schedules: none of the new recipes runs the clock across a lag frame boundary that
the recorder needs (`vblanks.mjs record` was not required).

## Yield per worker-hour, by class

Measured by the shell clock and commit times. The lane ran from 12:33 to 13:49, about 40
minutes of it in the final ledger rebuilds. The clock intervals are short for the amount of
work, so the ratio between classes is a better guide than the absolute rates.

| Class | Agreed (or reclassified) | Clock time | Yield |
|---|---:|---:|---|
| Entered without agreement: dead-code proof | 8 reclassified | 8 min | not agreement |
| Entered without agreement and auto recipes: shortened closes, two new ordinary screens | 9 | 12 min | about 45 / hour |
| Staged script commands with a return value or new observer field | 7 | 7 min | about 60 / hour, falling: the last spec found 2 |
| Pilot prefix fights | 17 (13 Mimic, 4 Axe) | 10 min plus plays | the last five takes yielded 4 (Skeleton 0, Ghost 0, Vorn 0, Bee rejected, Axe 4) |

The remaining stageable and near-a-save classes are under the stopping rule by expected yield,
not by a measured hour: each remaining stageable command is one or two functions behind a
dedicated observer, and the fight groups need state-specific play.

## Left, and why (hand-off)

* **Link panels (15).** Both engines must load the same link fixture; the ROM harness has no
  link-cable peer, and a staged block that drives the panel task needs a peer packet stream
  both engines see. Not attempted this pass.
* **C281 (2).** Both functions are first entered at poll 1399 by the bank 0068 load itself
  (the player at [0,0,0]; A presses change nothing in the projection), so the load-only control
  rules out any credit from bank 0068. A route from bank 0067 (World Map before Paradise) into
  the scene is the way in.
* **`Ivy_OnUpdateIdle` (1).** Entered by the Sword task in the testbench `staged/DB8D` scenario,
  whose reviewed outcome closes at the task's last state change (2358), before the first entry.
  Closing one poll later means a per-actor rule change in `tools/testbench/staged_outcome.mjs`;
  left for that lane's owner rather than bent here.
* **Two auto-recipe functions** and `lane9-solar-exposure-timestamp` (2 functions, a
  198,000-poll movie): not reached at this yield.
* **Remaining stageable (about 60).** Every one left is a void script command whose effect is
  on an object the quiet room (bank 0063) does not have (tile animations, the Count boss, orbit
  backgrounds, display tracks, moving platforms, scene NPCs) or that needs a dedicated observer.
  Each costs research plus an observer field for one or two functions: at or under the stopping
  threshold (see yields).
* **Near a save (about 430).** The large groups (Axe 24, Hresvelgr 25, Grid Attack 21, Armor 18,
  Skeleton 16, Vanargand head 16) need specific behavior states. Sword fights at the recorded
  rooms reached only 4 of the Axe's 28. Hresvelgr and the armors are wk-pilot-e's boss lane. The
  Nidhoggr duel (Grid Attack) is a grid minigame (`nidhoggr-4915-deep-grid`), not a sword fight.
  The Bee (3905) take was rejected (no objective reached at the prefix's arrival).
* **RTC error paths.** Need a harness RTC fault switch on both engines; not attempted.
