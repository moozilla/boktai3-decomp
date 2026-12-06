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
| GCL registry procedures run by `Script_InvokeRegistryCommand`, which stores the result in `gScriptVm.result` | ~16 | open, see below |

Fixes in commit `d960d685a3`. The Muspell head and factory fixes are latent: no replay differed, because the port happened
to fold those undefined values the hardware way. Replays after them: `auto/b29s`,
`auto/axe-landing-placement`, two Hresvelgr recipes `ROM match`; `actor/1E93`, `actor/5153`
pass (port-only).

## 3. t77-implicit-intro-control

Not a port difference. Traced in `notes/t77-first-difference_2026-12-02.md`: mGBA leaves
an implicit EEPROM partly unfilled (first 512 bytes FF), the port erases all 8 KiB. The
recipe is the deliberate control; `t77`, `t77-erased-opening` and `t77-erased-intro-outcome`
give both engines the same erased EEPROM and agree.

### Open: registry procedures whose result reaches `gScriptVm.result`

`Script_InvokeRegistryCommand` stores the procedure's return in `gScriptVm.result`, which a
script can test, so a procedure that falls off the end can make a script branch differently
on the port. No replay has shown it. Each needs its hardware r0 read from the ROM epilogue
(several paths each), then a UBFIX with that value: `PaletteBlend_AddFromScript`,
`Background_LoadMapsFromScript` (r0 = `Bg_SetupLayers` result), `Weather_ConfigureCooldown`
(`Mod` result), `Weather_Start`, `Weather_Stop`, `ScenePool_CreateEntryFromScript`,
`ArmorEffect_Stop`, `Actor_EndScriptControl`, `InteractionPrompt_ScriptMove`
(`Region_FindContaining` result), `PuzzleBlock_SwitchPaletteFromScript` (`Sound_PlaySong`
result on one path), `SceneActorReaction_ResetFlaggedState` (1 on the last path),
`MessageWindow_OpenFromScript`, `TextState_SetChoiceProcedures`, `sub_081F2B70`,
`sub_08180850`, `sub_08109264`. Run `python3 tools/port_fallthrough.py` for the full list
(213 findings left, most harmless as classified above).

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
