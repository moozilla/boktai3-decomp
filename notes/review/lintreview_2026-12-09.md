# lintreview 2026-12-09: PILE_DRIVER_RIG_START_WANDER (lint4, commit 9d773f1def)

**Hand-off.** Verdict: **REJECT**. 9d773f1def is reverted on `claude/wk-lintreview` (lint4's notes
and scripts are kept). TickRise is back to its grouping loop (grouping-loop errors stay at 22, total 42,
as on main). The reason is in the function's row of `notes/review/residue/lint-errors.tsv`.
Next step for a successor: TickRise needs a natural C form that stops cse from following the
frame test into the `frame <= 15` arm. A returning macro is not that form.

## The question

Did the original authors plausibly write a do-while(0) statement macro that ends in `return;`,
or is the macro the old grouping loop under another name?

## Evidence (all compiled here with scope or tools/check.py; the variants are in build/lr/, not committed)

| form | TickRise | TickHoverSelection | other wander sites (CheckContactTransition, TickSubjectAction x2, TickContactPause) |
|---|---|---|---|
| lint4 macro (do-while(0), ends in return) | MATCH | MATCH | n/a |
| same statements and return in a **brace block macro, no do-while** | 18/12 | n/a | n/a |
| do-while(0) macro without return, `return;` at the call | 18/12 | n/a | n/a |
| `static inline` transition, `return;` at the call | 18/12 | n/a | n/a |
| if (cond) SetState(2); else { wander } return; | 18/12 | n/a | n/a |
| `goto end;` from both arms to a label at function end | 18/12 | n/a | n/a |
| second test as `*counter > 7` | 18/12 | n/a | n/a |
| `} else if ((u16)frame > 7)` chain | 18/12 | n/a | n/a |
| plain statements (as on main) | grouping loop | MATCH | MATCH |
| family: 4-statement macro at 2 sites + returning 2-statement `WANDER2` macro at 4 sites | MATCH | MATCH | all MATCH |

## Reasoning

1. **The loop is the operative ingredient.** The identical statements, including the `return`, in
   a brace block macro give 18/12. Only the `do { } while (0)` wrapper matches. That is the loop's
   NOTE_INSN_LOOP_END stopping cse (fact 193; lint4's note says so too). The macro carries the
   grouping loop unchanged.
2. **Needed at one site.** TickHoverSelection matches in plain form, as it does on main; there
   the macro's `return` is redundant at the end of a void function. The second user is neutral, so
   this is a single-use knob with a harmless second use. The linter's single-use check does not see that.
3. **The family proves nothing.** A six-site family (both macros) matches everywhere, but the four
   two-statement sites match with or without it. A family that is free to add is not evidence
   for the original. Within TickRise itself, the sibling `SetState(rig, 2); return;` transition
   stays spelled out.
4. **No precedent.** No accepted statement macro in `include/` ends in `return` (the `break`s in
   `ghoul_disc.h` are real loop/switch breaks in inline functions, not macros).
5. The macro removes the `grouping-loop` error only because the linter does not look inside
   a two-use macro. The mechanism, a loop note that steers cse, is still there.

## Checks after the revert

* `nice make -j4`: `build/boktai3.gba: OK`.
* `tools/check.py`: PileDriverRig_TickRise MATCH, PileDriverRig_TickHoverSelection MATCH.
* `tools/concessions.py`: 42 errors (18 single-use-macro, 22 grouping-loop, 2 volatile), the
  same as main, and 4,811 warnings. The touched files have 1 error (TickRise's loop) and 0 warnings.
