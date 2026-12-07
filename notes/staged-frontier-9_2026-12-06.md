# Staged frontier, pass 9 (2026-12-06)

Lane wk-frontier9: the menu and town UI frontier, played by the pilot from the unedited bank
batteries (`rawBattery`, ordinary play; no staged recipe was needed). Branch
`claude/wk-frontier9`. Every recipe below has a reviewed closing outcome (an existing scene
observer, or projection fields), was kept by the pilot only when the port replay matched the
ROM at every poll, and goes through the ledger's first-poll, load-only and stage-omitted
controls unchanged. No check was weakened and `scene_observers.mjs` was not edited (that
would have rerun every control).

## Counts

C progress inventory (11,810). Before: a full rebuild of the branch point under `nice -j4`
(the ROM cache missed because `tools/emu/harness.c` changed on main at 21:30, so every ROM run
was redone; about 46 minutes). After: a cached rebuild after `git merge origin/main` (already
up to date), 1,017 recipes, 1,011 cached.

| Group | Before | After | Change |
|---|---:|---:|---:|
| Agreed in ordinary play | 7,709 | 7,795 | +86 |
| Agreed, staged on both engines only | 1,141 | 1,131 | -10 |
| **Agreed, all** | **8,850** | **8,926** | **+76** |
| No agreement (entered on the port only, or not entered) | 2,960 | 2,884 | -76 |

The staged row fell because 10 functions it held (options page and pause inventory pieces
first staged by `menu/pause/config`) are now agreed in ordinary play. No function lost
agreement. All six recipes pass with a ROM match and earn credit.

Credited by recipe (a function counted under the one recipe of this lane that enters it):

| Recipe | Functions |
|---|---:|
| `pilot-pause-swords-loan-card` | 20 |
| `pilot-pause-map-options-accessories` | 19 (9 new, 10 staged -> ordinary) |
| `pilot-pause-swords-loan-card` and `pilot-pause-dark-loan-borrow` both | 14 |
| `pilot-san-miguel-storage-discard` | 11 |
| `pilot-pause-items-escape` | 8 |
| `pilot-pause-items-escape` and `pilot-pause-swords-loan-card` both | 7 |
| `pilot-item-shop-move-and-discard` | 4 |
| `pilot-pause-dark-loan-borrow` | 3 |
| **Total** | **86** |

## Recipes

| Recipe | Bank | Polls | Outcome (observer or fields) | Newly entered on the port, no agreement before |
|---|---|---:|---|---:|
| `pilot-pause-items-escape` | 0042 | 2,675 | `expectedOutcome`: scene 4729 -> 2569 after escape item 26 | 15 |
| `pilot-pause-swords-loan-card` | 0042 | 4,303 | `san-miguel-storage-equipment-v1`: sword slots | 41 |
| `pilot-san-miguel-storage-discard` | 0066 | 3,426 | `san-miguel-storage-equipment-v1`: first sword slot cleared | 11 |
| `pilot-pause-map-options-accessories` | 0042 | 3,280 | `accessory-slots-v1`: first two accessories swapped | 9 (+10 staged-only made ordinary) |
| `pilot-item-shop-move-and-discard` | 0017 | 2,988 | `san-miguel-storage-v1`: first bag slot emptied | 4 |
| `pilot-pause-dark-loan-borrow` | 0042 | 2,868 | `dark-loan-v1`: loan balance 0 -> 18 | 3 beyond the loan-card take |

What they reach:

* **Pause items** (0042): sort, swap, discard, a timed item (19, `SceneHud_ApplyTimedSceneMode`,
  `PauseMenu_RequestEffectMode`), and escape item 26 (leaves the dungeon to scene 2569).
* **Valuables, retry panel, swords** (0042): the valuables page sort and swap; valuable 39
  opens the account / retry panel (`Hud_BeginRetryPanel`, the menu sequence group); its
  second choice shows the Dark Loan display as a child panel (`DarkLoan_OpenDisplay`,
  `MenuPrompt_*Child*`); the first choice, confirmed, runs the completion script that
  restores the room's entry state; then the sword page sort, swap and discard.
* **San Miguel storage** (0066): Continue lands on the town map; L then A picks the storage
  house, the keeper opens scene 2538. L/R in the mode column turn the category (0 and 1
  items, 2 equipment, the last one the GameState +0x160 table); the bottom icon discards with
  a confirmation (`Storage_UpdateCategoryConfirmation`, `Storage_BeginSelectedItemTransition`,
  the three `Storage_Begin*SpecialMove`, `Storage_CompleteCategoryRemoval`,
  `Storage_UpdateBrowseIntro`); the top icon in the last category swaps
  (`MenuPanel_SwapConsumableSlots`).
* **Pause map, options, accessories** (0042): page 0 is the map (A held with up turns the
  floor: `MapMenu_SelectDirection`, `MapScreen_RefreshAreaDisplay`); page 7 the options
  (`StatusOptions_SaveOptions` and the option input); page 5 the accessories (taking one off:
  `GameState_UnequipConsumableSlot`). Page 9 is Save and page 8 Sleep; neither entered a
  frontier function.
* **Item shop** (0017): town map R, R, A; the move icon swaps two bag items
  (`Shop_ClassifyItemMove`, `Shop_BeginItemSwapPair`), B after picking a slot
  (`Shop_BeginAlternateItemSelection`), the discard icon (`Shop_BeginItemRemoveMove`).
* **Dark Loan** (0042): leaving the loan display without a change
  (`DarkLoan_ConfirmPreview`), borrowing, then B on the account panel
  (`MenuSequence_BeginAnimation6`, `MenuSequence_SlideAnimationLeft`).

Tools added: `tools/pilot/tactics/pause-menu.mjs` (pause menu play by its own callbacks) and
observer reviews in `tools/pilot/recipe.mjs` (`p.review('observer', { observer, ...fields })`
writes an `outcome: { observer, samples }` recipe; one observer per segment, at least two
samples).

## Not reached, and why

* **Item-use kinds with no item in reach.** `SceneHud_DispatchSelectedAction` branches on the
  item definition's action kind (gUnk_08E61280, 16 bytes per id). Kinds 4 (ids 32-35, stat
  bonus), 8 (27-29) and 16 (10-11) start the Scene HUD / Menu transition groups (about 30
  functions). None of these ids is in any bank save's bag, item boxes or valuables
  (a scan of all 83 banks after Continue, GameState +0xA0 48 slots and +0x838 16 slots, found none), and the item shop's catalog (0824DF6C: 1, 13, 20, 19, 22, 25, 26, 3, 6, 15,
  17, 16, 23, 24, 18) sells none of them. They need a drop or chest later in play.
* **Data-dead branches.** No item id uses action kinds 10-14, so
  `PauseMenu_RequestSecondaryEffectMode`, `PauseMenu_ClearItemSlotValues`,
  `PauseMenu_ClearEquippedItemState`, `PlayerStatusPanel_RestoreStats`,
  `PauseMenu_BeginVitalRatioExchange`, `PauseDisplay_BeginRandomTransition`,
  `PauseMenu_BeginTypeThirteen/FourteenItemUse` cannot run, and with the secondary effect
  request the Health burst effect group (19 functions, created only from
  `SceneHud_FinishPageExit` when that request is set). `StatusPanel_BeginAccountSelection`
  has no caller and no pointer to it in the ROM, so the account quantity chain
  (`MenuPrompt_RampDisplay`, `MenuPrompt_UpdateChoice`, `MenuPrompt_UpdateDetail`,
  `PauseMenu_UpdateQuantityInput`, most of the Status panel unit) looks dead as well.
  Candidates for `tools/portcov/dead_code.py`; not edited here.
* **Save menu.** The `SaveMenu_*` rows belong to the link score panel's save, not the pause
  Save page; link lane.
* **Solar stand transfer** (`ResourceStation_TransferStoredResource`,
  `Player_UpdateHeldInteraction`): needs tether mode 7 at the stand and energy below its
  maximum; bank 0004 starts beside a stand with full energy. Not attempted further.
* **Camera offset** (`Player_BeginDirectionalCameraOffset`) needs tether mode 4 with L held.
* **Password decode** (4): needs a valid password, which means writing the encoder.
* Fights (Axe, Nidhoggr, armors, Hresvelgr) were left to the boss lanes.

## Hand-off

* The menu and town UI vein is nearly spent. What is left there is either data-dead (above),
  behind items no bank holds (kinds 4, 8, 16), or link-only. A take that first obtains item
  32-35 or 27-29 (a chest or a drop, if one exists) would open about 30 Scene HUD / Menu
  transition functions in one recipe.
* Bank 0066 and 0017 Continue onto the San Miguel town map, not the field: the segments here
  catch `continueSave`'s error, wait for `TownMap_OnUpdate`, pick the building with L/R and
  A, then call `beginSegment` in the field. L is storage, R R the item shop.
* `tools/pilot/tactics/pause-menu.mjs` drives pause pages by their callbacks (page numbers:
  0 map, 1 items, 2 valuables, 3 lens/frame, 4 swords, 5 accessories, 7 options, 8 sleep,
  9 save). Keys pressed during the page's blend ramp are dropped: wait about 30 frames after
  START before L/R.
* Random-walk exploration with frontier hooks (a key walk from a checkpoint, printing each
  frontier function first entered) found every sequence used here in minutes; the scratch
  script was not committed, but the pattern is a few lines on top of `openPilot`.
* Yield: about 86 functions from 6 recipes; the last two (shop 4, loan 3) were below the
  5-per-hour line, so the vein was stopped there.
* The ROM cache key includes the harness binary, so any `harness.c` change on main makes the
  next rebuild cold (about 45 minutes at -j4). Run the cold rebuild early in a lane.
