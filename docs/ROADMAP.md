# Roadmap: the four phases and the side threads

Tags: #process

The project's plan, as the owner sets it. [HANDOFF.md](HANDOFF.md) says where things stand
now; this file says where they are going. Numbers live in [PROGRESS.md](../PROGRESS.md).
[DONE.md](DONE.md) is the finite finish line: a checklist per track with today's values,
targets and stopping rules (`python3 tools/done.py`).

## The four phases

Every function passes through all four, but **aim straight for the last**: when you touch a
function, write it the way it will finally be.

1. **Draft** (done). Every function in the game has C: an exact match, or a guarded
   `#ifdef NONMATCHING` draft with a fuzzy score.
2. **Match** (done, 2026-11-01). Every function compiles byte for byte to the ROM: all 11,810.
   Register pins and empty `asm("")` barriers were allowed in this phase as a stopgap, and about
   16% of code still has them (the Register-pinned category in PROGRESS.md). A new pin is a
   last resort (`land --allow-pins`).
3. **No concessions**, in two steps:
   * **3a. Nothing addressed to the compiler** (done, 2026-11-16, bar three file-level
     `volatile` declarations). No register pins, no barriers, no compiler overrides, no
     `*(u16 *)((u8 *)p + 0x172)` access where a struct field fits. These are the linter's
     **errors** (`python3 tools/concessions.py`). They were tied to this compiler and this
     machine: a pin names an ARM register. With them gone the source is portable C.
   * **3b. No steering** (current). C that is valid anywhere but that nobody would write:
     arms that can never run, terms that are always zero, single-pass loops, constants parked
     in locals, unions of unrelated values. It exists only to nudge this compiler's choices.
     These are the linter's **warnings**, and two kinds are found from what the compiler does,
     not from spelling (`tools/deadcode.py`). Each warning is either rewritten as the C the
     authors plausibly wrote, or kept with a `concession-ok(kind): reason` whose reason is a
     claim about the original source (an SDK macro, a matched sibling), never about the
     compiler. The linter is incomplete, so a clean run is necessary, not sufficient: a new
     steering form found is a new linter kind.
4. **Cleanup** (runs alongside 3b, because the natural C is easier to find in a unit with
   real types and names; the main push comes after). Source that reads
   like the original and builds the same ROM:
   * **Names.** No `sub_XXXXXXXX` functions or `gUnk_XXXXXXXX` RAM objects left: every function,
     RAM object and ROM table has a real name (`Prefix_Action` for functions, see
     [REPORT_SUBSYSTEMS.md](REPORT_SUBSYSTEMS.md)), with `confidence=low` where it is a guess.
   * **Types.** Shared structs, enums and inline helpers in `include/`, one declaration each;
     comments that explain the game, not the matching.
   * **A real source tree.** Today most functions sit in their own `src/fn/sub_XXXXXXXX.c`. They
     move into units that cover contiguous runs of functions in ROM order, grouped by subsystem.
   * **The build places everything itself.** Code links in ROM order, and RAM objects are
     defined in sections whose order gives the original EWRAM/IWRAM addresses, so nothing in the
     source depends on an address. Today RAM objects are absolute symbols (`symbols/ram.csv`,
     [RAM.md](RAM.md)); the linker script and build tools will check that each object lands where
     the original put it. The design for this is still open.
   * **Studio.** One consistent, intuitive interface over the views added in the matching phases
     (several model-built views are functional but hard to read).

Phase 4 is also when the remaining `NONMATCHING` scaffolding, per-file helper copies and
compatibility declarations go.
It also revisits `goto` loops: phase 3 accepts one where a structured loop would be rewritten
by loop.c (a reversed counter, for example), and cleanup looks for the structured form the
original more likely had.

## Side threads

These run alongside the phases, and each feeds the others:

* **RAM annotation.** Every EWRAM/IWRAM object named, sized and typed, with one shared
  declaration ([RAM.md](RAM.md)); tracked in PROGRESS.md.
* **Data annotation.** ROM data decoded into editable forms (CSV, text, images) that
  round-trip in the build ([DATA.md](DATA.md), [DATA_TRACKING.md](DATA_TRACKING.md)).
  decomp.dev's data measure is this round-trip.
* **Script recovery.** [GCL](../gcl/README.md) belongs in the finished project.
  A reader should be able to trace an event from a scene to a script, change its
  behavior and recompile it. Track evidence for names and variable meanings
  independently from binary agreement ([DONE.md](DONE.md)).
* **Studio support** (`tools/studio/serve.py`). Every decoded table, actor, script, map and
  asset browsable and, where it makes sense, editable.
* **Translation and modding**, which the decomp serves: GCL scripts ([gcl/README.md](../gcl/README.md)),
  cutscenes ([CUTSCENES.md](CUTSCENES.md)), assets ([ASSETS.md](ASSETS.md)) and the fan
  translation [boktai3trans](https://github.com/moozilla/boktai3trans).
* **Tooling.** scope and matchsearch get better with every gap a worker reports
  ([tools/scope/README.md](../tools/scope/README.md) "Gaps").
