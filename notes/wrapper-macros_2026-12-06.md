# One-statement wrapper macros (2026-12-06)

Tags: #matching #concessions

Lane `claude/wk-macros`, branched from `main` at 676a75148a. Follow-up of
[housekeeping 2](housekeeping-2_2026-12-06.md) section 4: 11 single-use statement wrappers
(31 `single-use-macro` errors) that hid a `do { } while (0)` or statement-expression trick.

`tools/concessions.py`: **33 errors before, 30 after** (single-use-macro 28, volatile 2).
Warnings unchanged (5,099). Two wrappers are gone, nine are open; one hidden error surfaced
(`ARMOR_CAPTURE_COMPONENT_DELTA` in `TetherActor_BeginDirectedState`, see below).

Drafts and variant specs for every function below are in `build/scope/drafts/` of this
worktree (not committed); the variant generator is `build/scope/drafts/mkvar.py`.

## Fixed

### SCALE12 (PileDriverRig_TickWandering), commit 1

Trick: `do { x = scale12(value); } while (0)` doubled `x`'s refs (loop depth 2), so `x`
(priority 800 -> enough) beat the sine-table address for r3. Natural form: pass the product
straight to the helper, `x = scale12(rig->distance * gUnk_086149C4[(angle + 64) & 255]);`,
which also removed the `{ s32 radius = rig->distance; value = ... * radius; }` block. MATCH.
(The same spelling for z is worse: z keeps `value = ...; z = scale12(value);`.)

### ARMOR_ROUND_GRID_COMPONENT (Armor_UpdateModeAttackDecision), commit 2

The loop was not load-bearing: `dx = playerX - actorX; ... dx = (dx + 128) >> 8;` (plain
statements, also for the two `ARMOR_CAPTURE_COMPONENT_DELTA` uses) matches. The unused
macro was removed from `include/monsters/armor/armor_decision_ops.h`.

Side effect: `ARMOR_CAPTURE_COMPONENT_DELTA` is now used by one function only,
`TetherActor_BeginDirectedState` (tether_actor.c:1366), so the linter reports it there. That
use was a load-bearing trick hidden by the armor use. Plain `dx = player->position.x -
target.x` gives 24/24: `dx` (3 refs, live 11, priority 2727) loses r3 to the reloaded
`gTetherActor` value (3030); the loop's doubled set gave it 4 refs. Tried: two-step
`dx = ...; dx -= ...`, a `playerX` temp, `!= 0` tests, an `angle` temp, s16/u16/u32 types, and
a natural rewrite with `gTetherActor->` everywhere (no `savedActor`): all 24 or worse.
Best: `build/scope/drafts/ta3_nat5.c`. Needs dx with 4 refs or a life of 9 insns.

## Open (blocking decision and closest candidate)

| Macro (function) | What the trick buys | Best plain candidate |
|---|---|---|
| SCALE_AXIS (Skeleton_BeginKnockedFlight) | `speed` (Polar's param, 3 refs/25) needs priority > `actor` (3786) to take r4; the loop gives it 5 refs (4000). | 26/26 with `out->x = Scale12(gUnk_086149C4[(angle + 0x40) & 0xFF] * speed)`; tried param types u8/u16/s16/u32, angle types, caller-local speed, `random += 0x1C`, `Math_ShiftTowardZero(.., 12)` as in Dog/PoisonHand Polar: none moves speed above actor. |
| VORN_CENTER_COORDINATE (Vorn_SelectReachableEscapeCell) | Only the z use matters (x plain MATCHES). The block after the y load has exactly three local qtys (README fact 38: not sorted by priority), so the attribute byte takes r0; the loop's `centeredZ` copy is a fourth qty and gives a real sort. | 6/8 with plain `position->z = ((u32)z << 8) + 128;`; tried a block/local `centeredZ` (any type), `z * 256`, in-place `z = ...`, routing z through `Vorn_WriteHeight`, y temps: all leave three qtys. Need a natural fourth block-local value (or one fewer). |
| NAV_MESH_GET_NODE (NavMesh_FindRoute) | The loop notes before the `NAV_MESH_GATHER_LINK_MEMBERS` for loop keep jump2 from cross-jumping the copied loop-entry test (`cmp 0xff / count <= 5`) into another copy. | origin site plain: 26/22; destination site plain: 94/104. Function also carries `NavMesh_NextNodeSlot` (another steering helper). Needs a rewrite of the two gather loops. |
| SET_CHILD_SCRIPT (TutorialOtenko_ConfigureInteractionChildFromScript) | Doubles `orientation`'s refs (15 -> 17) so it outranks `world` (2645) for r8. `orientation` itself is reused as the start-script base, and the loop tail has another `do { } while (0)`. | 14/14 plain (either operand order). The function needs a rewrite from the ROM (the per-slot pointer walk looks invented). |
| LUN_READ_CONTACT_FLAG (Lun_HandlePlayerContact) | The ROM keeps a dead `ldr; ands r0, r7` (flags3D4 & 2, result unused) at both sites; the loop's reassignment of `phase` stops cse2 from substituting `phase` (r7, = 2) for the mask 2 in `Lun_ApplyContactFlag` at the first site. | 5/5: `if (Lun_ReadContextFlags(actor, phase)) DEBUG_PRINT();` at both sites (`build/scope/drafts/lu4_dbg.c`; also the bare call). Remaining hunk: `orrs r0, r7` vs ROM `movs r2, #2; orrs r0, r2` (cse2 replaced 262 by phase along the EBB through the `? 1 : 0` branch). Plain `phase = ...` assignment: 41/47 (phase loses its high register). `while (...) { ...; return; }` is load-bearing (an `if` is 29/25). |
| DUST_SAMPLE_ADDRESS (PuzzleBlock_SpawnDirectionalDust, 9 sites) | Statement expression with an inner loop: keeps `index * 2 + table` from being strength-reduced / reassociated. | `&table[index]` or `table + index`: 51/45. The whole function (unions for `size` and `point`, `dustScatter` reading a byte) needs a rewrite from the ROM. |
| FLICKER_CAPTURE_LOOKUP (FlickerParticle_StartSecondaryBurst) | Three uses; `randomMask`/`sine` captures are load-bearing for allocation (12/12 alone), the `polar.phaseMask = 255` one for reload rotation. | **2/2**: `randomMask = 1023; sine = gUnk_086149C4;` kept as macro uses, and velocityX written as `VanargandProjectile_Scale(sine[(angle + 64) & 255] * radius)` with no `polar` union (`build/scope/drafts/fl2_nounion.c`). Only reload choice #7 (`movs r0, #0xff`) differs: the ROM made one more (or one fewer) reload choice in NextRandom's second call; `AGBCC_SPILL=7:1` MATCHes. Literal `randomMask`/`sine` with this body: 15/20. |
| SERIAL_QUEUE_TAIL (Serial_ServiceInterrupt) | Keeps `writeSlot` apart from `writeSlot << 3` (no regmove tie: ROM `ands r1; lsls r3, r1, #3`). | site a plain 13/13, site b plain 17/17; a `u16 *slot = gSerialPacketQueue[...]` pointer 23/17; `QueuePacket(latest, (... ) & 3)` 61/59. |
| PALETTE_EXTRACT_CHANNEL (StatusScreen_FadeAndExit) | Not retried here; see housekeeping-2 section 4 (inner one-pass loop stops loop.c strength reduction of `buffer[bank * 16 + i]`). | |

No macro here looked like plausible original source used once; no `concession-ok` is proposed.

## Hand-off

* Landed: `PileDriverRig_TickWandering` (SCALE12) and `Armor_UpdateModeAttackDecision`
  (ARMOR_ROUND_GRID_COMPONENT), each `tools/check.py` MATCH, pushed on `claude/wk-macros`.
* Next, cheapest first: FlickerParticle (2 insns, one reload choice: find the extra reload in
  the second `NextRandom` / the `PARTICLE_RANDOM_READ_SAMPLE` shared macro), Lun (5 insns,
  one cse2 constant substitution), Vorn (needs a fourth local qty in one block), Tether
  (dx refs), Skeleton (speed refs). DUST, NavMesh, TutorialOtenko and Serial want rewrites of
  the whole function from the ROM.
* Scope gap: `try` hangs printing the preprocessor dump when a variant redefines a function
  (my spec bug, but the tool printed ~1.6M lines instead of the compile error).
