# Boss lane: Sabata and Nidhoggr, second pass (2026-12-13)

Tags: #readability #bosses #sabata #nidhoggr

This note follows `notes/boss-count-sabata-nidhoggr_2026-12-13.md`. Branch
`claude/wk-boss-sabata-nidhoggr`; I pushed after every step. Every unit in
`src/bosses/sabata` (54) and `src/bosses/nidhoggr` (43) matches. `nice make -j4` ends with
`build/boktai3.gba: OK`.

## Hand-off

* **Sabata is done structurally.**
  * There is one `struct Sabata` (`include/bosses/sabata/sabata.h`, 0xC68 bytes) over
    `struct BossActor`.
  * `SabataAttackActor`, the owner wrapper, `SabataActorImpact`, the spatial-query view and the
    BossInit and DecisionActor views are folded into it, and their headers are deleted.
  * Enums: `SabataMove` (16), `SabataControllerMode`, `SabataStep` (15), `SabataStepOutcome`,
    `SabataReactionStep`, `SabataScriptStep`, movement modes and attack flags.
  * 97 functions are renamed by role (`SabataMove_*`, `SabataStep_*`, `SabataReaction_*`,
    `SabataScript_*`, controller and helpers), and the unit files follow the names.
  * The doc is `docs/bosses/sabata.md`.
* **The Nidhoggr duel.**
  * `NidhoggrDuel` now has its move, step, reaction and script enums.
  * 54 functions are renamed by role (`NidhoggrDuelMove_*`, `NidhoggrDuelStep_*`,
    `NidhoggrDuelReaction_*`, `NidhoggrDuelScript_*`).
  * 16 members are named.
  * The doc is `docs/bosses/nidhoggr.md`, which covers the dragon and the duel.
* **The dragon (`struct Nidhoggr`, 0x72FC bytes) was already mostly named** and is not a
  `BossActor`. I left `large_scene_animation_controller.c` (3,756 lines) as it was, apart from
  documenting it.
* **Next:**
  * `Sabata_SelectStep`: remove `OutcomeAddress` (see the Fable list).
  * The dragon: the behavior step names inside `large_scene_animation_controller.c`, and
    `optionD`, `optionE` and `optionS`.
  * The remaining `struct Packed` view in `Sabata_ApplyPendingDamage.c`.

## Measures

| | Before (origin/main) | After |
|---|---|---|
| Sabata readability (clean, minor, hard) | 42, 41, 24 | 68, 27, 12 |
| Nidhoggr readability (clean, minor, hard) | 111, 143, 38 | 120, 135, 37 |
| Global linter | 3 errors, 4,989 warnings | 3 errors, 5,016 warnings |
| Slice linter | 0 errors, 203 warnings | 0 errors, 230 warnings |

The 27 new warnings are all `field-address` in `Sabata_SelectStep`. Each one is a read of
`*OutcomeAddress(q)`, a helper that returns `&sabata->stepOutcome`.

* **Where they came from.** On main the same helper returned the address through a nested
  `DecisionBytes` view, and the linter did not see through it. Folding the view into
  `struct Sabata` made the steering visible. It did not add any.
* **Why I kept them.** Reading `q->stepOutcome` or `sabata->stepOutcome` directly breaks the
  match (65%, register allocation across the whole 4.4 KB function). I did not restore a
  view to mask the warnings.

## Could not name

* Sabata: `unknown175`, `unknown4E1`, `unknown502`, `unknown505`, `unknown50C`, `unknown512`,
  `unknown514` and `unknownC28` (no reader, or none that settles them); and `base.unkA1`
  (cleared by both controllers).
* `SabataMove_HitRecoil` (0817E424) is not in the move table and has no C caller. Possibly
  dead.
* `SabataImpact_OnAttackContact` is empty.
* Duel:
  * `unknown17D`, `unknown186`, `unknown196`, `unknown1A9`, `unknown1BE` and `unknown920`;
  * `defense` (provisional), the collider body property and the fourth
    `SceneActors_SetHealthLimits` argument;
  * `messageParameter` (command 17);
  * `attackKind` and `attackParameter`.
* Dragon: `optionD`, `optionE`, `optionS`, the per-part `flags`, and `timer2`.

## For the Fable list

* **`Sabata_SelectStep`** (0817C3F4, 4.4 KB). The step and outcome logic is now readable with
  the enums, but it still has steering:
  * the `OutcomeAddress`, `StageHealthAddress` and `StageScriptAddress` helpers;
  * the `q` alias;
  * a `zero` local;
  * the `goto callback` and `random_fallback` jumps.

  Replacing any of these with direct member access breaks the match. It needs a matchsearch
  run.
* **Locals that mirror `sabata`.** `SabataStep_*`, `SabataMove_Shoot`, `_Spin`, `_Stagger` and
  `_Knockback`, `Sabata_FireProjectile` and `Sabata_UpdateFrame` keep a second pointer to
  `sabata` (`actor`, `stateData`, `volume`, `owner`, `path`). Folding any of them changes
  register allocation; `dealias.py` tried each one.
* **`Sabata_FindPlayerInBox`** reads `base.playerPositions[i]` as raw words at 0x110. Indexing
  the array does not match.

## Needs a change outside my slice

* `Player.unk2D` (player/player.h) is the player's facing (Sabata_OnDamage and
  SabataMove_Stagger use it as the knockback direction; the duel uses it the same way).
* `BossActor.unkA1` is cleared by every boss controller each frame. Name it in
  `include/bosses/boss_actor.h`.
* `struct BossActor.playerPositions` holds `struct ContactPosition *`, but callers such as
  `Sabata_RouteNearPlayer` cast `gPlayers[0]->position` to a `struct ContactPosition *`. The
  player's position type should be `struct ContactPosition` or share a common type with it.
