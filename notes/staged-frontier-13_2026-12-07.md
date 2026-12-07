# Staged frontier, pass 13 (2026-12-07)

Tags: #port #coverage #pilot #monsters

Lane wk-frontier13, branch `claude/wk-frontier13`. Work list from the hand-off of
[staged-frontier-12](staged-frontier-12_2026-12-07.md), in order of functions per recipe:
monster groups (update, attack and death states), a Solar Station room with an enemy, tarot
cards 33-35, and a sample of the "near a save" entries. Every recipe here is ordinary play
from an unedited bank battery (`rawBattery`). No staged recipe was added and no check was
weakened. `src/`, `include/`, the port layer, the continuous pilot,
`tools/portcov/solar_irqs.mjs` and `tools/emu/harness.c` were not touched.

## Counts

C progress inventory (11,810). Before: `coverage/*` at the branch point (`402277243a`).
After: `git merge origin/main`, then `nice build/venv/bin/python tools/portcov/rebuild.py -j2`.

| Group | Before | After | Change |
|---|---:|---:|---:|
| Agreed in ordinary play | 7,837 | 7,841 | +4 |
| Agreed, staged on both engines only | 1,124 | 1,124 | 0 |
| **Agreed, all** | **8,961** | **8,965** | **+4** |
| Not agreed | 2,849 | 2,845 | -4 |
| Frontier "needs real play" | 1,179 | 1,177 | -2 |
| Frontier "near a save" | 468 | 466 | -2 |
| Frontier "stageable" | 63 | 63 | 0 |

No function lost agreement. A per-address diff of `rom_agreement_kind` shows only the 4 gains
below. There are 1,024 recipes. The replay took 2,418 s at -j2 (14 of 1,024 cached).

## Recipes

### `pilot-white-forest-vorn-dark-fang` (+4)

Bank 0034, story 114 (White Forest after Sabata), scene 4025, trance gauge full
(GameState +0x608 = 1000). Route: 4025 CD23, 4031 CD23, 4036 CD23, then 4043, the room of a
Vorn (procedure 1529, spawned with `M=512`, motion flag 0x200). 4036 is a slippery floor (hint
1697). `p.navigate` stalls on it, so the segment slides wall to wall: up, left, then
alternating up+right and down+right along row 6 to the CD23 door.

Predicted from the code and confirmed:

* `Vorn_Init` registers a Vorn with motion flag 0x200 as a grab target
  (`TargetRegistry_RegisterActor(..., SceneActorReaction_SetMotionMode)`).
* Dark Fang (B as Black Django, `Player_UpdateGrabMotion`) calls that callback through
  `PlayerGrab_Hit`. Mode 0 (the bite) installs `heldControl`, the default
  `SceneActorReaction_BeginReactionSound`. Mode 1 (the release) installs `releaseControl`,
  which the Vorn overrides with `Vorn_ResumeReactionRoute` (it asks `Vorn_HasActiveResponse`).
* A killing bite skips the release. The first take bit repeatedly, killed the Vorn in one
  grab and gained only 2. The segment's attack is one B press per Dark Fang, then no input
  until the grab motion (player mode 12) ends.

The recipe has 2,296 polls. The Vorn's room-actor row is reviewed before the fight (type 25,
hp 240) and at the close (hp 202). Strict replay: pass, ROM match.

New: `SceneActorReaction_BeginReactionSound`, `SceneActorReaction_SetMotionMode`,
`Vorn_ResumeReactionRoute`, `Vorn_HasActiveResponse`.

Dark Trance is not available in every late bank. In bank 0029 (before Sabata), Select+L never
leaves ability 0. Bank 0034 is the first bank checked where it works.

## Yield by group

The session ran about 35 minutes from branch to the Vorn recipe, plus the 40-minute final
ledger.

| Group | Time | Functions | Per hour |
|---|---:|---:|---:|
| Grab targets (Vorn) | ~15 min of play after the code reading | 4 | ~16 |
| Grab targets (Golem) | ~5 min, one failed route | 0 | 0 |
| Axe, Ghoul, Bee, Golem states (reading) | ~10 min | 0 | 0 |
| Solar Station with an enemy (reading) | ~3 min | 0 | 0 |
| Tarot cards 33-35 (reading) | ~3 min | 0 (1 possible) | 0 |
| "Near a save" sample of 20 | ~5 min | 0 | 0 |

Only the Vorn recipe cleared the bar of about 5 functions per hour. Everything else
in the groups below either needs a long route for one function or cannot run at all.

## Not reached, and why

* **Golem grab and release** (expected +1, `SceneActorReaction_TurnBackToRoute`, the default
  `releaseControl`, which the golem does not override). Every golem spawner passes `M=512`.
  The nearest golem room with Dark Trance is 4608 from bank 0040 (route 4579, 4587, 4595,
  4602, 4608). The take stops in 4579 at a numbered gate that opens only after the skeletons
  in the room are cleared. From bank 0041 the route is five rooms of ghosts, slimes and
  hounds. That is a long fight route for one function. The segment was dropped.
* **Axe hold and release states.** Both Axe spawners (procedures 1626 and 1627) pass `M=512`,
  but `Axe_Init` never registers the axe as a grab target, so `SetMotionMode` never installs
  its held and release controls. Those states are dead in the original game.
* **Ghoul, Bee and Golem update states.** Most missing states are entered from script
  commands or route nodes (a route-node action byte or a GCL cue), not from combat. A field
  fight does not reach them. Each needs its own scripted scene, one or two functions each.
* **Solar Station wallet-to-energy branch.** `ResourceStation_TransferStoredResource` is
  already agreed (pass 12). The branch that moves the wallet into energy is inside it, so a
  room with an enemy beside a station adds basic blocks, not functions: 0 functions.
* **Tarot cards 33-35.** `SceneHud_IncreaseStatBonus` (agreed through card 32) takes a stat
  index. Indices 0-2 pick the stat directly. Only index 3 and above call
  `SceneHud_SelectUpgradeableStat`, which picks the lowest upgradeable stat. Of the remaining
  cards, only card 35 passes such an index. That is +1 function for a route into another
  dungeon's chest table (9943 or 9947 in a later bank). Not routed.
* **Ice boulder animation** (`IceBoulder_UpdateDamageAnimation`,
  `IceBoulder_UpdateBehaviorAnimation`, `IceBoulder_AnimateSparkleTransition`; near 3955 and
  4105). `UpdateBehaviorAnimation` is a per-kind update reached through a pointer, and it calls
  `UpdateDamageAnimation` only when behavior bits 0x10 and 2 are clear. The recipes that
  already shoot boulders in 3955 do not reach it, so those boulders probably use another kind
  (`IceBoulder_UpdateHealthAnimation` is the other candidate). Which placement uses the
  behavior kind was not found in this pass. Not probed.

## "Near a save": sample of 20

Twenty of the 468 entries were sampled across categories. No cheap class remains. Each entry
is one of:

* a single function behind a long route or a specific fight state (for example a boss phase,
  or a monster state entered from a route node);
* a menu or HUD branch that needs an item or flag the nearby bank does not have;
* code that cannot run in the original game because of its data.

Two dead-by-data findings:

* **Cell gates** (`src/objects/passage_barriers/`). `PassageBarrier_InitializeFromScript`
  chooses the update from the `t` flags: bit 0 selects `UpdatePassageBarrier`, bit 1
  `UpdateForcedDirection`, and anything else `UpdateConditionalBarrier`. Every gate the
  scripts place (`place_cell_gate`, 29 calls) passes 17 or 9, so bit 0 is always set.
  `UpdateForcedDirection`, `UpdateConditionalBarrier`, `TestForcedPassage`,
  `ClampPlayerEdge` and `TestTraversalMode` never run (5 functions).
  `PassageBarrier_TestPlayerEdge` is still reachable, from `TestPassage`, in action mode 4 at
  a gate.
* **Collection book.** `CollectionBook_UpdateMenu` passes `pageChanged` as a constant 0, so
  `CollectionBook_RefreshPage` (frontier row "near a save", lane9-clock-doll) never runs.

These should move from "near a save" to an "unreachable in the original" class so they stop
counting against the definition of done (`docs/DONE.md`).

## Replay cache

The cache and romcache copied from the pass 12 worktree were not reused here:
`rebuild.py --plan` reported 0 of 1,013 replays cached even after the port was rebuilt and its stamps
written. The key inputs were hashed per part (wasm, `functions.json`, harness, baserom, node,
tool files, `blocks.json`, the stable types digest and the stable trace digest). The part
that differs was not found in the time available. This pass paid one full replay. The next
worker should diff the key parts between this worktree and a fresh one before copying.

## Hand-off

* **The frontier is below the yield line.** After the Vorn, no remaining monster, station,
  tarot or "near a save" group found in this pass gives about 5 functions per hour. What is
  left is one function per long route, script- or route-driven states, or code that is dead in
  the original game. This is a finding for `docs/DONE.md`: count the dead-by-data functions
  above as unreachable, and decide whether single-function routes are worth playing.
* **Grab targets.** Other monsters registered with motion flag 0x200 may have their own
  `releaseControl` override, like the Vorn. Check each `*_Init` for one: that gives +1 or +2
  per monster with the Vorn segment's single-bite attack. The default `TurnBackToRoute` needs
  any registered monster that has no override (golem, from bank 0040 or later, after the 4579
  skeleton gate).
* **Card 35** is +1 if a route to its chest is ever cheap.
* **Replay cache:** see above.
