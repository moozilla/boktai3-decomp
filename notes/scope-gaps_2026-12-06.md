# Scope gaps and wrapper macros, pass 4 (2026-12-06, branch `claude/wk-scope1`)

This branch is based on `claude/wk-macros3` with `origin/main` merged in. It follows
`notes/wrapper-macros_2026-12-06.md`, `-2` and `-3`. Part A adds the scope
tooling those passes were missing. Part B takes the seven steering macros again
using that tooling. None of the seven landed. For each, the decision that blocks it is now named
exactly, below.

## Part A: tool changes (each has tests and a section in `tools/scope/README.md`)

| piece | files | tests |
|---|---|---|
| `scope.py FILE.c FUNC dump --list / PASS [--short] [--grep RE] / --diff [A.c] B.c` | `tools/scope/passdump.py`, `scope.py cmd_dump` | `tests/test_scope_passdump.py` (4) |
| `hoist` reports what loop.c itself counted and decided | `tools/scope/loopdump.py`, `scope.py cmd_hoist` | `tests/test_scope_loopdump.py` (4) |
| `why` recognizes regmove ties | `tools/scope/regmovescan.py`, `scope.py regmove_scan_note` | `tests/test_scope_regmove_scan.py` (5) |
| `scope.py FILE.c FUNC shapes LINE\|TEXT [notie:A:B\|pri:A>B\|reg:A:rN]` | `tools/scope/shapes.py`, `scope.py cmd_shapes`, `shape_decision` | `tests/test_scope_shapes.py` (7) |
| linter kind `grouping-loop` (scored) | `tools/concessions.py` | `tests/test_concessions.py` class `GroupingLoop` (4) |

More detail on each piece:

* **`dump`** lists the `-da` pass dumps by name. `--diff` canonicalizes pseudo, label and UID
  numbers, then names the first pass where the two variants diverge and the
  differing insns.
* **`hoist`** shows, for each loop and each loop pass, the real insn count as loop.c saw it
  and the threshold that applies (26 or 13 for movables, 30 or 15 for givs, minus
  3 per hoist). It shows every movable with its numbers, including ones folded into an equal set,
  every giv kept or reduced, and the verdict on reversing the loop ("no counter",
  "can reverse", "reversed"). It reports this even when nothing moves.
* **`why`** handles regmove ties. For a tie (or a "Could fix" that was not made), it replays
  `fixup_match_1`'s forward scan. It reports the insn where the scan stopped and the reason
  (a loop note, a label, a jump, a call, a set or use of the source or destination,
  or a source that does not die).
* **`shapes`** works from a fixed catalog of rewrites that preserve semantics:
  * swap operands;
  * split, join or compound an assignment;
  * a temporary;
  * inlining a temporary or giving one a separate name;
  * moving a declaration to an inner or outer scope;
  * converting between for, while and guarded-do loops;
  * moving a statement up or down past independent statements;
  * changing a declared type, with a "check the range" caveat.

  It also rewrites statements of inline helpers that FUNC calls. With a target, it ranks the
  variants that flip that decision first, then by how close the whole function gets. It never
  generates pins, barriers, empty loops or volatile.
* **The linter** now reports `grouping-loop`: a single-pass `do { } while (0)` used only
  for grouping, with no `break` or `continue` of its own. `once-loop` is now only the
  do-while(0) that a `break` or `continue` of its own leaves early.

### Linter counts

* Before: 23 errors and 5,099 warnings, 51 of them `once-loop`.
* After: **74 errors** (23 plus the 51 new `grouping-loop`) and 5,048 warnings, with 0 `once-loop`
  left.

All 51 old `once-loop` sites turned out to be grouping only. The 51 sites (not fixed, as the task asked):

* `src/bosses/count/ContactActor_UpdateRetreat.c:14,58,63`
* `src/bosses/nidhoggr/duel_bursts.c:17`
* `src/bosses/vanargand/ActorSoundPhase_UpdateConditionalStop.c:42`
* `src/bosses/vanargand/SpriteTrail_CreateFixedEffect.c:38`
* `src/bosses/vanargand/SpriteTrail_CreateMotionEffect.c:37`
* `src/effects/bat_flock.c:447-450` (4)
* `src/engine/math/ScalarApproach_ApplyClampedProfileArray.c:13`
* `src/engine/resource_registry.c:13,18`
* `src/engine/video/anim/Random_InitValueTable.c:12`
* `src/engine/video/palette/Palette_ApplyObjectFade.c:107`
* `src/engine/video/sprite.c:495,575,576`
* `src/link/player/ActorEffect_SelectFlashingValue.c:18`
* `src/link/player/LinkPlayer_EmitConvergingParticle.c:45`
* `src/link/records/PanelText_DrawDecimal.c:18`
* `src/link/session/SceneActorTarget_UpdateWaitThenReturn.c:53`
* `src/link/wireless/battle/wireless_game_items_and_display.c:888`
* `src/link/wireless/rfu_manager/RfuManager_StartChildConnect.c:49`
* `src/link/wireless/trade_menu/WirelessGameMenu_UpdateActiveRound.c:72`
* `src/link/wireless/trade_menu/WirelessGameMenu_UpdateSelectionExchange.c:32`
* `src/minigames/coffin_bike/MotionActor_DispatchRequestedState.c:54`
* `src/monsters/skeleton/skeleton_main.c:996`
* `src/monsters/sword/Sword_UpdateDamage.c:62,63`
* `src/npc/otenko/Otenko_EnterProjectedIdle.c:32`
* `src/npc/otenko/Otenko_StartProjectedMove.c:43`
* `src/objects/coffin/tether_actor.c:864`
* `src/objects/pile_driver/PileDriverRig_TickRise.c:26`
* `src/player/appearance/character_model.c:627`
* `src/player/appearance/player_visuals.c:586`
* `src/player/movement/Player_GetForceDirection.c:97,98`
* `src/scene/actor/registry/SceneActorRegistry_UpdateActors.c:31`
* `src/scene/collision/spatial_index.c:31`
* `src/script/demo_manager.c:86`
* `src/system/clock/SunClock_GetPhase.c:54,64,101,111`
* `src/system/clock/clock_events.c:26`
* `src/ui/hud/stage_icon/StageIconDisplay_TickReveal.c:7`
* `src/ui/title/mode_menu.c:167`
* `src/ui/title/tutorial_otenko.c:2326`
* `src/ui/town/dark_loan.c:726`

`src/lib/libgcc/Libgcc_MultiplyInt64.c` already excused its loop as `once-loop`. The excuse
is now `concession-ok(grouping-loop)`; it is a libgcc idiom.

Many of these are the same lever, which matters for fixing them. A `do { } while (0)` adds
NOTE_INSN_LOOP_BEG/END. That does two things:

* flow counts references inside it at loop depth + 1, which raises the register's
  global-alloc priority (see SET_CHILD_SCRIPT below);
* the loop notes stop regmove's forward tie scan (see PALETTE).

So a natural replacement has to supply the same allocation or tie decision by other means.

## Part B: per-macro results

None landed. Every finding is reproducible from the scratch files named below, which are in
`build/` and so not committed.

1. **PALETTE_EXTRACT_CHANNEL.** Not landed. The best natural draft, `pa2_blue.c`, is 3/1.
   * Blocking decision: `why 87` reports that regmove made the forward tie of `blue` (pseudo 43) to
     `color` (39). The scan reached color's death at insn 89 (line 28) with nothing between.
   * The ROM ties red and green through the constant temporary and keeps blue untied (an AND
     where color dies).
   * In straight-line C only a loop note, label, jump or call stops that scan, and none of
     them is natural here.
   * `shapes` on lines 26, 27 and 28 with `notie:blue:color` flips only a `u16`/`s16` blue.
     That variant unties the named value, but temporary 58 is still tied to color, so it stays 3/1.
   * Reusing color as the product (`pa6_V8`) gives 20/20 register-only differences, because
     color dies twice and goes global.
   * `probe` finds no single decision.
2. **FLICKER_CAPTURE_LOOKUP.** Not landed. The natural `drafts2/f2_idxptr.c` is 15/17.
   * Global-alloc priorities:

     | value | priority | register |
     |---|---|---|
     | `=255` | 561 | r8 |
     | sine | 537 | sb |
     | `1023` | 531 | sl |
     | `gRandomIndex` | 526 | |
     | `gRandomTable` | 520 | rematerialized |

     The ROM wants table > sine > 1023 > 255.
   * The what-if `AGBCC_PRI` table +17..+50 alone gives 15/15 or 14/14. table +30 with 255 −40
     gives 9/9; no knob combination matched.
   * Locals for table, sine or mask (`build/w4/fl_*.c`) score the same or worse.
3. **LUN_READ_CONTACT_FLAG.** Not landed. `drafts2/lu4_dbg.c` is 5/5.
   * At site 1 the draft applies `orrs r0, r7` where the ROM has `movs r2, #2; orrs r0, r2`: cse2
     substitutes the phase constant's register.
   * `probe` does not model that substitution (gap).
   * `shapes` cannot rewrite the `if` around it (gap).
4. **DUST_SAMPLE_ADDRESS.** Not landed. `hoist` on `w3/pd5_locals_u16.c` (81/77) names the decision:
   * In pass 1 there are 210 insns and a call in the loop. After the earlier hoists the threshold
     is down to −2 (13 minus 3 per hoist), so `=15` is kept: −2×4×4 < 210 (4 equal sets, lifetime 4).
   * In pass 2 there are 184 insns and the threshold is back to 13. `=15` is moved: 13×4×4 = 208 ≥ 184.
   * Lever: make the pass-2 loop at least 209 insns, or have only 3 equal sets or a shorter lifetime.
     No natural shape found yet.
5. **SCALE_AXIS.** Not landed. `drafts2/sk_plain.c` is 26/26.
   * The inline speed parameter is pseudo 122, with priority 1200 (3 refs over 25 insns live). actor has 3786.
   * `shapes` on line 2692 with `pri:122>actor` flips nothing.
6. **SET_CHILD_SCRIPT.** Not landed. The macro's `do { } while (0)` is the whole trick.
   * The plain store `*(s32 *)(orientation + byteOffset) = ...`, in either operand order or as
     `[0]`, gives 14/14 register-only differences (`build/w4/sc_*.c`).
   * `vs` shows why. Inside the do-while, flow counts each reference at loop depth 2, so
     orientation has 17 refs (priority 2666) instead of 15 (1764), and byteOffset 17 instead of 15.
   * With 15 refs orientation falls below world (2645) and slot (2237), so r8, sb and sl rotate.
   * A natural fix needs orientation at 16 refs or more (floor_log2 steps from 3 to 4) without a
     grouping loop. The likely route is the ROM rewrite the second pass suggested: separate
     per-field pointers rather than reusing `orientation` as the start-script base.
7. **NavMesh_NextNodeSlot** (`src/scene/terrain/nav_mesh.c:111`). Not landed, but this is the
   closest of the seven.
   * With plain `i++` the function is 50/52.
   * `why 1616` names the decision: gcse PRE replacement 9. The destination loop's `i + 1` shares
     pseudo 509 with the origin loop (10) and the final loop (11), and is hoisted into the j-loop
     exits.
   * **`AGBCC_NOPRE=9` alone gives MATCH.** Undoing 10 or 11 as well is much worse.
   * The helper's copy (`*currentSlot = slot; return *currentSlot + 1`) kills `i` at the start of
     the latch block, so `i + 1` is not anticipatable there.
   * Variants tried (`build/w4/nm_*.c`, `nm_shapes*.py`):

     | variant | result |
     |---|---|
     | while form, break form, `i += 1`, increment at the end of the body | same, 50/52 |
     | a separate loop variable (`k`, `u`, `v`, or a new `n` in several declaration spots) | worse |
     | `nodes[destinationRegion->nodes[i++]]`, or `i++` right after computing `node` | **1/1** |

   * The 1/1 variants are the lead. The only remaining difference is that the ROM increments at
     the latch, after the gather loop, while the draft increments before it.

## Tool gaps found (not yet closed)

* **`shapes`**:
  * The catalog has no rewrites of control statements (if/while conditions), call arguments,
    or nested subexpressions such as `a[i]` to `a[i++]`. The NavMesh lead came from a manual try
    of exactly that rewrite.
  * It has no PRE target. Add `pre:N` (flips when PRE replacement N is gone) using the
    existing `pre` scoring.
  * The `notie:A:B` match counts any unnamed tied output as A, which is loose.
  * Inline parameter copies have no name in targets. Use the pseudo number (`pri:122>actor`).
* **`probe`** does not model cse2 replacing a constant with a register that already holds it
  (LUN).
* **`hoist`** hides the "?" verdict for movables that are already matched.
* **The linter** could say which grouping-loop sites are carrying allocation weight (loop depth) and which carry a
  regmove stop. A `vs` against the loop-free form would tell them apart.

## Hand-off

* **Start with NavMesh_FindRoute.** Begin from `build/w4/nm_tincmid.c` or `nm_spostinc.c` (1/1).
  * The goal is the latch increment without gcse PRE replacement 9 (`why 1616` on `nm_vi.c`).
  * Try forms where the destination loop's latch block sets `i` from something other than `i + 1`,
    or where the dest loop's `i + 1` is not anticipatable at the j-loop exits.
  * Then add the `a[i]` to `a[i++]` rewrite and a `pre:N` target to `shapes`.
* **SET_CHILD_SCRIPT** needs orientation at 16 refs or more. Rewrite the function from the ROM
  (`build/scope/drafts2/to_rom.txt`, `to_new.c` is 200/199).
* **DUST**: the threshold arithmetic is exact in `hoist`. Look for a natural loop body that
  is at least 209 insns in loop pass 2.
* **PALETTE, FLICKER, LUN, SCALE_AXIS**: the decisions above are exact. Each needs either a
  new rewrite kind in `shapes` or a ROM rewrite of the whole function.
* Scratch: `build/w3/` (third-pass copies plus edit scripts), `build/w4/` (this pass),
  `build/scope/drafts2/` (second-pass drafts). None is committed.
