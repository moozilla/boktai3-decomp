# UI: how a menu screen is built and driven

Tags: #ui #menus #shop #title #structs #subsystems #modding

Code: `src/ui/` (1,870 functions). Written 2026-12-14 by the read-ui lane from the matched C.
**Measured** means seen in the emulator (`tools/emu/harness` with a bank save, `dump`/`poke`
and `shot`); everything else is a reading of the code and says (guess) where it interprets.
The lane note is `notes/read-ui_2026-12-14.md`.

## The shape every screen shares

A menu screen is one **task** (`include/engine/task.h`): `Task_Create(list, size)` allocates the
screen's whole state as one block whose first 0x18 bytes are the `struct Task` header, and
`Task_SetCallbacks(task, update, destroy)` installs the per-frame update and the destructor.
The creator then runs an `Initialize` function that loads resources and returns < 0 on failure
(the creator then `Task_Kill`s the task and returns 0). Screens are started by script commands
(the GCL registry, `data/actor_registry.csv`), so a screen's options arrive as script
keywords read with `Script_SeekToKeyword('x')` and `Script_GetValue()`.

* **State machine.** The update calls the current state through a function pointer. The shop
  keeps two: `callback` (the screen's state, set with `Shop_SetControllerCallback`, which
  resets `frame` to 0xFFFF so the state's first frame is 0) and `action` (the outer step:
  wait 32 frames for the fade, run, then finish). The title tutorial keeps a `mode` and a
  `phase` and indexes handler tables; it sets `entryPending` so a handler can do its setup on
  its first frame. A state returns nonzero to close the screen.
* **Input.** States read `gPadState[0].pressed` (edges) and `.held`. Grids go through
  `struct SceneInputGrid` (`include/ui/widgets/scene_input_navigation.h`): 9 columns of 4
  cells, each holding the slot it selects or -1; `SceneInput_Move*` skip empty cells,
  `SceneInput_SetGridFlags` closes groups (catalog, buttons), and `savedSelection` remembers
  the cell a move started from. Yes/no prompts are `SceneInput_BeginChoice`/`TickChoice` on
  a selection byte and a blink byte.
* **Drawing.** Sprites are `struct AnimSprite`s on an animation list; bit 0 of `flags` hides
  one (`AnimSprite_Hide`). A screen marks what changed in a flags byte and redraws once per
  frame from it (the shop's `interactionFlags`, `SHOP_UI_*`, consumed by `Shop_UpdateDisplay`).
  Text goes through the message window (`MessageWindow_*`) and the scrolling dialogue;
  numbers through `SceneHud_ShowFourDigits`. Palette pulses (`struct SceneInputHighlight`)
  tick every frame.

## Shop

Units `src/ui/town/shop/` (121 functions), layout `include/ui/town/shop.h`, panel
`include/ui/widgets/scene_input_panel.h`. Measured in San Miguel's item shop (bank save 0017;
town map UP UP, LEFT x5, A; inside, walk up to the clerk Lita and pick お買い物): the four
modes, `modeIndex`/`mode`, `page`/`pageCount` and the catalog contents (review note
`notes/review/rv-read-ui_2026-12-14.md`). The task sits at 02009C54 in that shop.

**Creation.** Five script commands create the same task (`Task_Create(11, 0x1D24)`), differing
in `catalogMode` and `category` (which grid: 0 equipment, 1 items, 2 accessories):

| Command | Creator | catalogMode | category |
|---|---|---|---|
| 744F | `Shop_CreateWeaponShop` | 0 | 0 |
| 3019 | `Shop_CreateItemShop` | 1 | 1 |
| 7300 | `Shop_CreateAccessoryShop` | 2 | 2 |
| 3050 | `Shop_CreateTravelingMerchant` | 3 | 1 |
| 661E | `Shop_CreateGariGariKunStall` | 4 | 1 |

`Shop_InitializeController` builds the catalog (`Shop_BuildUnlockedEquipmentCatalog`,
`Shop_BuildAccessoryCatalog`, `Shop_BuildUnlockedItemCatalog`, or the script's own list in
`Shop_ReadScriptCatalog`), loads the panel (`Shop_InitPanel`), the message box and the
completion script, starts the screen fade and sets `action` to `Shop_WaitForController`.

**Layout (`struct Shop`).** `display` (the panel: task header, resources, the drawable, and
`sprites[69]` by `enum SceneInputPanelSprite`: inventory cells from 5, catalog cells from 21,
equipped marks from 41, the four-digit number from 49, comparison digits from 54), text
pointers, the flag and mode bytes, `page`/`pageCount`, `catalog[7 * 8]` (ids, -1 empty),
`destination`, `frame`, the flying pair `transition`, the selection `grid`, the mode menu's
`modeGlyphs`, `completionScript` and the two callbacks, and the palette `highlight`. The size
check pins it to 0x1D24. Earlier code read it through nineteen overlapping views; the overlap
came from a 0x134-byte catalog that every reader indexes as `page * 8 + 0..7`.

**States.** The screen shows the catalog ("GOODS LIST n", blue buy prices) on the left, the
bag in the middle and the mode menu, a column of four icons, on the right. The mode menu
(`Shop_TickModeMenu`; B there closes the shop) cycles `mode` through 4, 1, 3, 2 top to bottom
with up and down (`modeIndex` 0-3); A starts the mode (`enum ShopMode`):

| mode | icon | what A does | entered by |
|---|---|---|---|
| 4 `SHOP_MODE_TRADE` | coin | buy a catalog item, or sell a bag item (orange sell price, "Sell this?") | `Shop_BeginTradeSelection` |
| 1 `SHOP_MODE_REARRANGE` | arrows | pick a bag item and move or swap it to another cell | `Shop_BeginRearrangeSelection` |
| 3 `SHOP_MODE_SORT` | grid | "Sort the bag?" yes/no, then `Inventory_SortConsumables` (or the equipment/accessory sort) | `Shop_BeginSortConfirmation` |
| 2 `SHOP_MODE_DISCARD` | trash | "Throw this away?" yes/no | `Shop_BeginDiscardSelection` |

The shop opens on the mode menu with trade highlighted (`mode` 4, `modeIndex` 0); a sort or a
cancel returns there through `Shop_BeginBrowse`. After a purchase, sale or discard
the `Shop_Resume*Selection` helpers put the cursor back in the same mode. Each mode moves to
action selection (`Shop_TickActionSelection`), a confirmation
(`Shop_TickPurchaseConfirmation`, `...Sale...`, `...Discard...`, `...Sort...`) and a
transition (`Shop_Tick*Transition`) in which `transition` flies the item's sprite between
cells over 12 frames. L and R turn catalog pages (`Shop_HandlePageKeys`); Select holds the
clock page (`Shop_HandleClockShortcut`). When a state returns nonzero, `Shop_RunController`
plays song 0x119, fades out and `Shop_FinishAndCallScript` calls the completion script with
`purchased` and `sold`.

**Where to change things.**

| What | Where |
|---|---|
| Which items a shop sells | its script's catalog keywords (`Shop_ReadScriptCatalog`) or the unlock lists the builders read |
| Prices | `SceneItemValue_Calculate*` (`src/ui/town/shop/`): sale percentage by condition, modifiers and grade (see [SHOP_PANEL.md](../SHOP_PANEL.md)) |
| Grid positions | `SceneInputPanel_InitWidgets`: inventory at x 112 + 24 * column, catalog at x 8 + 24 * column, rows at y 32 + 24 * row, buttons at x 216 |
| Mode menu order | `sModeOrder` in `Shop_TickModeMenu` |
| Sounds | `Sound_PlaySong` in the states: 0x107 confirm, 0xDC cursor, 0x38A move, 0x119 close |
| Number cap | `SHOP_NUMBER_MAX` (999) in `include/ui/town/shop_panel.h` |

## Tutorial Otenko (title demo)

Unit `src/ui/title/tutorial_otenko.c` (98 functions), layout `include/ui/title/tutorial_otenko.h`.
The Master Otenko of the title screen's explanation demo (procs 1474–1485 of the title script):
he appears at the screen's corner, flies to points the demo names and changes faces while the
demo's text runs. **Measured** in the title demo with a bank save (idle at the title until the
demo starts, `dump` of `gTutorialOtenko` = 020003C8 every 30 frames, `poke` of `phase` for the
faces the demo does not use).

**Task.** `TutorialOtenko_GetOrCreate` (script command 8AAB, and any command when Otenko is
missing) creates one task of 0xFA4 bytes and links `gTutorialOtenko`. Each frame
`TutorialOtenko_Update` handles messages (a message to his name whose first value is 0 removes
him), highlights the nearest marker, runs the handler of `mode`, then the scale and sound steps.

**State machine.** `mode` (4 bits) selects the table, `phase` (12 bits) the handler:

| mode | phases | measured |
|---|---|---|
| `MARKERS` (1) | Otenko hidden; the sixteen hint markers wait for the player | marker half not reached by shipped scripts (command A3AA unused) |
| `MOTION` (2) | 16 moves: hover, four entrances, show, hide, fly to rest, fly to a point, walk, two palette fades, signal, glow, burst | demo: show at rest (5) at start, fly to point (9) at x 63, 93, 123, 153, 172, 180 every 8 frames |
| `EXPRESSION` (3) | faces: smile 1, talk 2, grin 3, stern 4, doze 5, worry 6, dismay 7, surprise 8, vanish 9, grow 10, shrink 11, fade 13 | demo: 1, 3, 6, 2, 5; poked: 4, 7 (low), 8, 9 (ball of light), 10/11 scale 127/64, 13 |

Animation sequence = phase + 1 for faces. At rest he bobs one pixel (y 138–142 measured); after
`idleDelay` without a button (`TUTORIAL_OTENKO_NIGHT_IDLE_DELAY` / `_DAY_IDLE_DELAY`) he dozes
until a button is pressed.

**Script commands.** 5B01 setup (`-p x,y,z -s entrance`, the demo uses `-p 60,140,0 -s 5`),
one command per face, fly-to (`-t x,y`), fly-to-rest, walk-to, hover-facing, palette fade
and back, glow-at, burst, hide, mirror (`-r`, measured: sets the sprite's mirror bit) and
remove. The registry keys are in the comments above each function.

**Where to change things.**

| What | Where |
|---|---|
| The corner he rests in | `TUTORIAL_OTENKO_REST_X`/`_REST_Y` |
| How long until he dozes | `TUTORIAL_OTENKO_DAY_IDLE_DELAY`, `_NIGHT_IDLE_DELAY` |
| Fly time | the 32-frame step count in `TutorialOtenko_FlyToRest` / `FlyToPoint` |
| Palette fade length | `fadeLength` = 50 in `TutorialOtenkoPalette_BeginFade` |
| Sounds | `SE_TUTORIAL_OTENKO_APPEAR` 286, `_VANISH` 287, `_CHIME` 288 |
| Marker reach | `interactionRadius` (200) set in `TutorialOtenko_Init` |

## Password screens and the modifier menu

`src/ui/title/password.c` decodes a 24-character password: each two-byte character is found in
a 64-entry alphabet (`GlyphTable_FindPair`), giving 6-bit codes; a CRC-16 checks them, and the
decoded name and three values go to the player name and `GameState.values08`.
`Password_DecodeWordList` decodes every entry of a script's word list in turn (a test loop,
guess).
`src/ui/modifier_menu/`: `Modifier_ReadPackedValue` reads a six-bit field of the unlocked bike
parts, options or colors; `Modifier_ApplyAmount` applies one modifier (kinds 0, 7-10 and 12
scale by tenths, the rest add), capped at 999 for the stat previews.
