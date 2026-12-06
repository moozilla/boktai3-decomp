# Port versus ROM differences, 2026-12-06

Tags: #port #coverage #ubfix

The strict `portcov-v3` ledger (`coverage/SUMMARY.md` at `03c887de90`) listed seven recipes
that differ from the ROM: six `pilot-hresvelgr-*` at poll 4,747 and `t77-implicit-intro-control`
at poll 1,632. Polls are zero-based input polls (`Input_UpdatePadStates` entries).

## 1. Hresvelgr: projectile pool killed at creation on the port

| | |
|---|---|
| Visible difference | poll 4,747: Hresvelgr z 3297 (port), 3298 (ROM) |
| First differing word | poll 1,722, `gHresvelgrProjectilePool` (0x02000244): port 0, ROM 0x0200F424 |
| Instruction | `Hresvelgr_CreateProjectilePool` (081A4EEC) tests `Hresvelgr_InitializeProjectilePool(...) < 0` on r0 |
| C line | `src/bosses/hresvelgr/Hresvelgr_InitializeProjectilePool.c`: the function falls off the end |
| Class | undefined behavior the GBA resolves by accident (CLAUDE.md, UBFIX) |
| Fix | `#ifdef UBFIX return 0;` in the initializer; commit `38f31bd6f5` |
| Replay after the fix | all nine `pilot-hresvelgr-*` recipes `pass, ROM match` (six were `ROM different`) |

On hardware the initializer ends with r0 left over from `Anim_SetKeyframes` (positive), so
the creator keeps the pool. Compiled for wasm the value is undefined; the port's optimizer
took the `< 0` branch, `Task_Kill` ran the destroy callback and cleared the global. The pool
was missing for the rest of the fight. The chain, measured with `tickdiff.mjs`:

* poll 1,722: the boss spawns; the global and the heap layout differ from here on (port
  allocations land elsewhere, which is why whole-RAM diffs looked noisy after this poll).
* poll 4,461: the ROM fills projectile slots at 0x0200F4xx (callback 081A4BF9, an impact
  explosion); the port has no pool.
* poll 4,585: `gRandomIndex` (0x03005308) splits, 613 on the port, 627 on the ROM:
  `Hresvelgr_EmitImpactExplosions` (081A4AEC/081A4B0C) and `Camera_UpdateShake` (082272F6)
  draw randoms only on the ROM.
* poll 4,710: `Hresvelgr_SetRandomTravelTarget` (store at 0819C738..0819C786) draws a different
  travel target (port x/z 3957/3440, ROM 3542/3643) from the shifted index.
* poll 4,747: the boss moves toward its target; z is the first projected field to differ.

Reproduce (regression check: before the fix the first command reports `ROM different`):

```sh
build/venv/bin/python tools/portcov/rebuild.py -j2 --entry-only --only '^auto/pilot-hresvelgr-'
node tools/portcov/diagnostics/recipe_rundir.mjs tools/portcov/recipes/pilot-hresvelgr-boundary-pass.json \
  build/portcov/batteries/7fdf8c6660d3bf26dec02ef6fa5127e858f3b3a8ca22fe91d435d01443e4e748.sav build/portcov/hres
node tools/autopilot/tickdiff.mjs build/portcov/hres --ticks 1700,1722,1750 --regions 2000244:4 --wasm build/port/game/game.wasm
```

`tickdiff.mjs --ticks` samples a sparse list of polls on both engines, which made the
bisection cheap (30 samples of EWRAM over 4,600 polls in one run).

## 2. The class: non-void functions that fall off the end

`tools/port_fallthrough.py` compiles every game source with the port's flags and `-DUBFIX`
and lists clang's `-Wreturn-type` findings. At the start of this run: 232 (measured; 213 after these fixes) (the Hresvelgr
initializer among them). An explicit `return 0;` matched for none of them, so every fix is a
`#ifdef UBFIX` block naming the inherited value.

| Group | Count | Status |
|---|---:|---|
| Creator tests the result `< 0` (Hresvelgr, Muspell head) | 2 | fixed |
| Factory falls off only when `Task_Create` returned NULL (r0 = 0 on hardware) | 16 | fixed (13 by pattern, 3 by hand) |
| `SceneMessages_Enqueue` (r0 = `SceneMessages_FindReceiver` result; no caller tests it) | 1 | fixed |
| Task update/destroy callbacks registered through `Task_SetCallbacks` as `void` | most of 80 "pointer" uses | harmless: the scheduler discards the result |
| Called only as a statement | 84 | harmless |
| Switch defaults that cannot be reached (`SceneActor_GetDirectionFlags`) | few | harmless |
| Wireless operation table (`gUnk_086056EC`, run by `Callback_InvokeActor`) and link session states (`void (*)(void)`) | ~25 | harmless: results discarded |
| GCL registry procedures run by `Script_InvokeRegistryCommand` (result in `gScriptVm.result`), and six unreferenced functions | 16 | harmless: no script reads these results, see below |

Fixes in commit `d960d685a3`. The Muspell head and factory fixes are latent: no replay differed, because the port happened
to fold those undefined values the hardware way. Replays after them: `auto/b29s`,
`auto/axe-landing-placement`, two Hresvelgr recipes `ROM match`; `actor/1E93`, `actor/5153`
pass (port-only).

## 3. t77-implicit-intro-control

Not a port difference. Traced in `notes/t77-first-difference_2026-12-02.md`: mGBA leaves
an implicit EEPROM partly unfilled (first 512 bytes FF), the port erases all 8 KiB. The
recipe is the deliberate control; `t77`, `t77-erased-opening` and `t77-erased-intro-outcome`
give both engines the same erased EEPROM and agree.

### Registry procedures whose result reaches `gScriptVm.result`: none is consumed

`Script_InvokeRegistryCommand` stores a registry procedure's r0 (through `_call_via_r0`) in
`gScriptVm.result`. A script sees that value only when it uses the command as an operand,
`{ command KEY ... }` inside `if`/`eval`/an assignment (`Script_DecodeOperand` type 0x80,
`slot[1].value = gScriptVm.result`). Disassembling every procedure
(`python3 tools/assets/gcx.py dis > build/gcx/all.txt`) gives 27 commands used that way
(`Inventory_HasItemFromScript`, `Solar_GetLevel`, ...); none of them is among the 231
fall-through functions. So the ten registry procedures that fall off the end
(`PaletteBlend_AddFromScript`, `Background_LoadMapsFromScript`, `Weather_ConfigureCooldown`,
`Weather_Start`, `Weather_Stop`, `ScenePool_CreateEntryFromScript`, `Actor_EndScriptControl`,
`InteractionPrompt_ScriptMove`, `PuzzleBlock_SwitchPaletteFromScript`,
`MessageWindow_OpenFromScript`) cannot change script behavior, and the other six
(`sub_081F2B70`, `sub_08180850`, `sub_08109264`, `ArmorEffect_Stop`,
`SceneActorReaction_ResetFlaggedState`, `TextState_SetChoiceProcedures`) have no reference in
the ROM at all (no symbol use, no `address|1` word anywhere in the image). Measured hardware
r0 for the record: `Weather_Start` the weather state (left by `Weather_EnterPhase`);
`Weather_Stop` the same or, when no phase change, its own address from `_call_via_r0`;
`Weather_ConfigureCooldown` its `result` local on every path (an explicit `return result;`
does not match); `PaletteBlend_AddFromScript` the `'W'` keyword value. With this, all 213
remaining `tools/port_fallthrough.py` findings are classified harmless; rerun the gcx check
when a new script use of a command appears.

## 4. The 198 port-only recipes

All are testbench scenarios: 186 `actor/*`, 8 `menu/*`, 4 `example/*`. None has a ROM
interval, so none can show a difference; the class is "staging only on the port" (the runner
marks any host call or RAM write as a mutation, `tools/testbench/worker.mjs`).

| Recipes | Reasons recorded (measured) |
|---|---|
| `actor/*` (sampled `actor/1E93` Ratatosk, `actor/5153` Script Combat Actor) | equipment pokes (`Inventory_SetEquipmentEntry`, `Player_RefreshActionEquipment`), spawn through `Script_RunBlock` on the registry key, placement poke, forced damage |
| `menu/{weapon,item,accessory} shop`, `menu/link {lobby,save}`, `menu/{monster,forging,collection} book` | spawn through `Script_RunBlock` on the registry key, RAM writes |
| `example/ghoul`, `example/props-and-projectiles`, `example/script-and-c`, `example/menu` | forced solar gauge, injected structs, host `Script_Call`, typed script variable writes |

The ten `menu/pause/*` scenarios and `example/replay`, `example/solar-bank` open their screens
by input only and match the ROM (rerun on this branch). The way to give the port-only ones
ROM agreement is a staged-on-both recipe: the same GCL procedure through `covcall` on both
engines with a `stageWitness`, as `tutorial-otenko-controller.json` does. The 43 `auto/*`
runner errors are the scene-fixture outcome schema (another lane).

### Port-only gap, measured from `coverage/ledger.tsv` (`03c887de90`)

250 symbol functions are entered only by port-only recipes (7,930 entered, 7,680 with
agreement). 228 of them are reached only through `actor/*` smoke scenarios; the largest
single sources are `actor/E00D` Scene Palette Fade (13), `actor/DB8D` Sword (12),
`actor/BD3D` Story Character (11), `actor/F41A` and `actor/80E2` Roaming Object (10 each),
`actor/BEF5` Mimic (10). By category: effects 53, field objects 49, monsters 41, menus 37,
scene actors 29, bosses 21, link 11, engine 6, player 2, libraries 1.

* **Menus (8): redundant, no gap.** Every shop and book function they enter already has ROM
  agreement elsewhere: the three shops by ordinary play (`shop-1929-equipment-trade`,
  `reachability-item-shop-transactions`, `reachability-accessory-shop-move`), the books
  staged on both (`monster-book-bestiary`, `forging-book-navigation`,
  `collection-book-navigation`).
* **Actors (186): runner limitation.** The scenario spawns the actor by running a
  synthesized GCL block through `Script_RunBlock` (plus equipment pokes, a placement poke and
  forced damage). The ROM harness can only call an existing procedure (`covcall`). Of the six
  largest sources, only DB8D (Sword) is created by any script `chara` (procedures 1622 and
  1623, with arguments); E00D, BD3D, F41A, 80E2 and BEF5 appear in no script `chara`
  (`python3 tools/assets/gcx.py chara`), so they come from room data or C. Two ways to give
  them ROM agreement: (a) a harness op that writes the same synthesized block into EWRAM on
  both engines and runs it at the same poll (staged on both, with a command-omitted control),
  or (b) ordinary-play routes to the rooms that place them (`coverage/FRONTIER.md` lane).
* **Examples (4)**: forced solar gauge, injected structs, host `Script_Call` and typed script
  variable writes; diagnostic by design.

No port-only recipe can show a port difference until one of those exists; none was found.

## 5. BIOS arithmetic

The port's `Div`/`Mod`/`Sqrt`/`ArcTan`/`ArcTan2` (`port/hw/bios.c`) agree with libmgba 0.10.5
on 80,560 cases (`port/tests/hw_mgba.c`, extended in this run with every ArcTan2 diagonal
x = +-y over the full range and all vectors within +-300, where the BIOS's mixed `>=`/`>`
octant tests could differ). Build note: the oracle segfaults when linked against the
`~/git/mgba` checkout (API drift); `port/hw/build.py --mgba-rom baserom.gba` with the
Homebrew libmgba passes.

## Next steps

1. A harness op for staged-on-both synthesized blocks (section 4a), owned with the ledger
   lane; then rerun the 186 actor scenarios as staged-on-both recipes.
2. Rerun `tools/port_fallthrough.py` and the gcx `{ command ... }` check after source changes;
   a new finding whose result a caller or script tests gets a UBFIX like section 1.
