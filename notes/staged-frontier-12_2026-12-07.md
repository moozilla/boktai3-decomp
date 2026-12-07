# Staged frontier, pass 12 (2026-12-07)

Tags: #port #coverage #items #pilot #tooling

Lane wk-frontier12, branch `claude/wk-frontier12`. Work list from the hand-off of
[staged-frontier-11](staged-frontier-11_2026-12-07.md): first the replay cache key, then the
tarot cards, Cola, the Solar Station transfer and camera offset, then the next frontier groups.
Every recipe here is ordinary play from an unedited bank battery (`rawBattery`). No staged
recipe was added and no check was weakened. `src/`, `include/`, the port layer, the continuous
pilot and `tools/emu/harness.c` were not touched.

## Replay cache key

Pass 11 found that a copied port cache was not reused in a new worktree. The port replay key
hashed two files whose bytes depend on the checkout, not on the code:

* `build/port/game/types.json` carries a `stamp` built from source mtimes.
* The block trace (`trace-blocks.json`) carries per-unit data digests and a `module` field
  taken from LLVM IR, whose `; ModuleID` line is the absolute source path.

The wasm itself is reproducible. `tools/portcov/rebuild.py` now keys a replay on stable digests
of those two files with the unstable fields dropped, and on only the
`scene_observers.mjs` layouts that the recipe names (adding an observer no longer invalidates
every cached replay). `rebuild.py --plan` prints how many replays are cached, reused and still
to replay, without running anything. Tests:
`test_replay_key_ignores_checkout_dependent_bytes` and
`test_replay_key_follows_only_the_observer_layouts_it_names` in `tools/portcov/test_portcov.py`.

The new key format means one full replay (2,662 s at -j2). After it, the final ledger in this
worktree took 17 s (1,023 of 1,023 cached). Reuse records (`build/portcov/reuse`) are still
path-dependent: their unit digests come from `port/build_game.py`'s IR digests, which include
the `; ModuleID` and `source_filename` lines. That file is in the port layer, which is
off-limits for this lane. Normalizing those two lines there would let a reuse record travel too.

## Counts

C progress inventory (11,810). Before: `coverage/*` at the branch point (`030fde59a6`).
After: `git merge origin/main` (already up to date), then
`nice build/venv/bin/python tools/portcov/rebuild.py -j2` with the replay cache.

| Group | Before | After | Change |
|---|---:|---:|---:|
| Agreed in ordinary play | 7,827 | 7,837 | +10 |
| Agreed, staged on both engines only | 1,124 | 1,124 | 0 |
| **Agreed, all** | **8,951** | **8,961** | **+10** |
| Not agreed | 2,859 | 2,849 | -10 |
| Frontier "needs real play" | 1,186 | 1,179 | -7 |
| Frontier "near a save" | 471 | 468 | -3 |
| Frontier "stageable" | 63 | 63 | 0 |

No function lost agreement. A per-address diff of `rom_agreement_kind` shows only the 10 gains
below. There are 1,023 recipes.

## Recipes

### `pilot-white-forest-tarot-card` (+6)

Bank 0032, story 110, scene 4217. The White Forest chest table (text#9942, u16 triples of
type, item and flag) has tarot card 32 at entry 0 with item flag 92. Each room places the
first untaken entry of its pair (`place_random_items`, procedure 1131). In this bank, flag 92
is still clear, so room 4076 holds the card. Route: 4217 CD22, 4192 CD22, 4158 CD22,
4136 CD23, 4095 CD22, 4066 CD23, 4071 CD22, then 4076. Defeat the tentacle; the chest appears.
The bag is full, so drink an energy item (12) first. Open the chest, then use the card from
the pause item page. The recipe has 7,076 polls and is reviewed with `consumable-bag-v1`.

New: `Hud_DrawStatusMetersAndCounts`, `SceneHud_IncreaseStatBonus`,
`MenuTransition_BeginSelectedWidget`, `SceneMenuPanel_FinishMotionDelay`,
`PauseMenu_OnItemUseDelayUpdate`, `MenuTransition_UpdateTimedMessage`.

Room 4121's pair (entries 4 and 5) is already taken in bank 0032. That is why pass 11's slime
room had no chest.

### `pilot-sealed-prison-solar-station` (+4)

Bank 0004, story 23, scene 2799. The room has a Solar Station (DC21) at (384, 1152). The
wallet (GameState +0x77C) holds 500 and energy is full.

1. Hold A in the open for sequence 7.
2. At the station, press and hold A for sequence 8: the station interaction and the transfer
   that runs every frame while A is held.
3. Walk up-left into the wall for sequence 4, then hold R for the camera look-out.

The recipe has 2,295 polls. The new observer `player-station-camera-v1` reviews the wallet,
energy and `cameraOffsetActive` (0 → 1).

New: `ResourceStation_TransferStoredResource`, `Player_BeginResourceStationInteraction`,
`Player_UpdateHeldInteraction`, `Player_BeginDirectionalCameraOffset`.

Energy stays full because shooting first to spend energy failed the take's play standard.
Every shot in an empty room is a miss ("connected 0/6 strikes"). The transfer's
wallet-to-energy branch therefore does not run in this recipe; it needs a room with a target
beside a station.

### Dropped: the L quick step

A recipe for L with action request kind 0 (sequence 2) replayed with a ROM match but added
nothing. The field player runs `Player_UpdateActionModeMovement` with table `gUnk_08610B70`,
where sequence 2 is `Player_UpdateResourceDash` (already agreed). `Player_UpdateBriefAction`
is sequence 2 only in `gUnk_08610C0C` (`Player_UpdateInteractionMovement`). The recipe and
segment were removed. The new observer `player-position-v1` stays in `scene_observers.mjs`.

## Not reached, and why

* **Cola (item 11).** Skipped. `Inventory_AddItem`, `Inventory_RemoveItem`,
  `Inventory_HasItem` and `Inventory_RollIcePopStick` already agree. The Winner Stick trade
  is script procedure 1861 (has 31, remove, add 11). Only the winner basic block of
  `Inventory_RollIcePopStick` is missing, so it would gain no function.
* **Tarot cards 33-35.** Untaken cards exist in tables 9943 (entries 0 and 2) and 9947 in
  later banks, in other dungeons. All four tarot item definitions are kind 4 with different
  parameters. Card 32's effect is `SceneHud_IncreaseStatBonus`, reached through a pointer, not
  a direct call. Whether another card reaches a different HUD function was not checked. Check
  the kind-4 handler's switch on the parameter (+6: 1, 0, 2, 4) before spending a route on it.
* **Player sequences 9, 13, 14, 16, 17 and 18** (`Player_UpdateHeldEnergyBurst`,
  `Player_UpdateSpiralRelease`/`Afterglow`, `Player_UpdateChargedBurst`,
  `Player_UpdateSpiralBurst`, `Player_UpdateActionEighteen`). Besides their own bodies, only
  cutscene cues start these sequences (`PlayerCue_Motion17`, `PlayerCue_StateMotion` for
  action modes 3, 4 and 5 in `src/player/cutscene/player_cue_commands.c`). They are story
  scenes in other forms, not field inputs.
* **Frost, Cloud and the high status rolls** (`Player_OnWeaponHitApplyFrost`/`Cloud`,
  `Player_RollFirst`/`SecondWeaponHitStatusHigh`). `Player_BuildActionModifiers` installs
  them from the weapon definition (`gUnk_08E6092C`, 0x20 bytes per kind, modifiers at
  +0x0C/+0x10). Frost is kinds 31 and 40, Cloud 32 and 41, modifier 12 is kind 42 and
  modifier 10 is kind 46. No bank owns any of these (owned at most: 3, 26, 11, 9, 14, 6;
  24 in banks 0050-0058). The forge successors are at +0x18..+0x1E. Reaching 31 or 32 takes
  two forges (24 → 27 → 31/32), each about 7,000 polls of the timing game, for one
  two-instruction callback each. That is below the yield bar.
  `Player_ModifyValueByRemainingLife` (modifier 3) and
  `Player_ModifyValueByEquipmentLevel` (17) are on no weapon in the table.

## Hand-off

* Copy `build/portcov/cache` and `build/portcov/romcache` from this worktree to the next
  worker's checkout. With the content-only key, `rebuild.py --plan` should report nearly all
  replays cached. Normalizing the IR digests in `port/build_game.py` (port-layer owner) would
  make `build/portcov/reuse` portable too.
* The station's wallet-to-energy transfer needs energy below maximum. Find a Solar Station
  room with an enemy, and spend energy on it first.
* Remaining Player frontier entries are mostly link-mode, cue and weapon-modifier code (see
  above). The next field-play groups in `coverage/FRONTIER.md` by yield are the monster
  groups (Axe, Hresvelgr, Armor, Skeleton, Bee, Ghoul, Golem).
