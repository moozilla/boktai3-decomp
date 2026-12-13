# Worker playbook: matching with scope

Tags: #matching #process

How to take a function from the ROM to C that compiles byte for byte to it. Read
[ROADMAP.md](ROADMAP.md) for the phases and [HANDOFF.md](HANDOFF.md) for where things stand. The matching loop itself
is [tools/scope/WORKER.md](../tools/scope/WORKER.md); this file is the frame around it.
The previous playbook (wip/ files, explain.py, family rounds) is kept in
[history/WORKER_2026-10-24.md](history/WORKER_2026-10-24.md).

## Aim for the final form

The project is in phase 3b (ROADMAP.md): every function matches, the register pins and
barriers are gone, and the work now is the steering C the linter reports as warnings
(`python3 tools/concessions.py`; "Linter warnings" below has the ignore rule). **Aim for
ordinary C**: no register pins (`register T x asm("rN")`), no `asm("")` barriers, never a
compiler override, with struct fields, real types and names, written the way the original
authors would have. Pins are heavily discouraged: each one is phase 3 work someone has to
undo, and the C that gives the same allocation has again and again been easier to find
than it looked. The landing commands refuse a match that adds pins or barriers unless you
pass `--allow-pins`.

Work systematically: in ROM order through a subsystem, staying on a function until it
matches. Don't sort for likely wins, don't skip the hard ones, don't hop between
functions when one gets difficult. When progress stalls the next step is more
diagnosis or a different approach, not another function.

## Stay on a function until it matches

A function is finished when it matches. Finding the compiler decision that blocks it is
progress, not a reason to stop: the next step is the C that produces that decision. Hard
functions take hundreds of compiles and hours, and many that one model left as hopeless were
matched later (`Ratatosk_UpdateDefeatSequence`, `081F4CF8`, after a round where GPT-6 Pro
set it aside). There is no compile or time budget.

When one approach stops paying, change the approach, in roughly this order:

1. `why` on the first real difference of every hunk, confirmed with a knob, and the C
   spellings the mechanism suggests (tools/scope/WORKER.md).
2. Recover what the original source had: the struct, macro or inline helper a matched
   relative uses (`scope.py like`, `tools/relatives.py --c`, `scope.py fields`).
3. Rewrite the function, or the stuck part of it, fresh from the ROM instead of patching
   the draft.
4. A persistent search: `tools/matchsearch` keeps every hypothesis, the best candidates and
   the compiler evidence across a long search, and keeps sources that are structurally right
   even when their byte distance is worse.
5. Read the agbcc source behind the decision (`build/scope/agbcc/gcc`; scope names the
   function and pass).
6. Fix or extend the tool so the next step becomes visible, and record the gap.

**Pinned matches and holdouts.** Settle for less than ordinary C only after extreme effort:
all six steps above, every remaining hunk explained by a mechanism proved with a knob, the C
for each tried and recorded in the function's matchsearch store, and no well-founded idea
left. Then:

* If pins or barriers make it match, land it with `--allow-pins`. A pinned match keeps
  progress moving and is better than a holdout. Its note says which allocation decision the
  pin forces, the knob that proved it, and the pin-free C tried, so phase 3 starts from there.
* If it still won't match, it is a **holdout**: keep the best ordinary-C draft in its
  `#ifdef NONMATCHING` branch, write the function's note (the differing instructions, the
  mechanism, what was tried and what was ruled out, and the path of the matchsearch store),
  list it as a holdout in your final message, and go on to the next function. A holdout is handed to a stronger model with your store and notes, so they
are the most valuable thing you leave. Being stuck for a while, a hard-looking diff or a
long function is not a holdout.

**Don't stop the run.** Keep going until every function in your queue is matched or a
holdout. A quota floor or the owner's stop is a checkpoint: commit what matches, keep the
best draft of the current function and write its note.

## Setup

* A worktree: `tools/worktree.sh NAME` (seconds; clones the built base `../b3-base`,
  which `sh tools/base.sh` keeps at origin/main). In a desktop-app worktree:
  `tools/worktree.sh --here`.
* scope's instrumented compiler lives in `build/scope/agbcc/`. In a new worktree link
  the main checkout's (`ln -s MAIN/build/scope/agbcc build/scope/agbcc`) or build it:
  `sh tools/scope/build_agbcc.sh`.
* Check with `tools/check.py FILE.c` (one unit, seconds) or scope. **Never run `make`
  or `tools/build.py` in a worker**: the full ROM build runs once per batch at
  integration. No whole-corpus sweeps either.
* To check a complete copy without touching source, use
  `tools/check.py src/effects/bat_flock.c --draft build/bats.c --match-only`.
  The original path places the unit's tables. A scratch filename alone can
  leave pointers to those tables at the wrong addresses. Preserve relative
  include paths when copying a file.
* Use `build/venv/bin/python` for tools that need the venv (scope re-execs itself).
  Scratch files go under `build/` in your worktree, never fixed `/tmp` paths.
  Use `tools/source_layout.py FUNC` to find an existing C file.
  [The source layout](SOURCE_LAYOUT.md) describes where new files and headers go.

## The loop

[tools/scope/WORKER.md](../tools/scope/WORKER.md) is the procedure. In short:

1. **No C yet** (`scope.py todo`): `scope.py new FUNC` opens a workspace
   (`build/scope/work/FUNC.c`); `scope.py rom FUNC`, `like FUNC` (matched functions
   with similar code), `fields OFF...` (structs with members at those offsets) and
   `tools/relatives.py FUNC --c` give you the program to write.
2. **A draft** (`#ifdef NONMATCHING` in src/): copy the unit to a scratch file and run
   `scope.py FILE.c FUNC`. It prints MATCH or the differing hunks with the C line,
   RTL insn and pass that produced each.
3. `why UID` / `why all` explains a difference from the compiler's own traces and
   names a lever. **Confirm with a knob** (`AGBCC_PRI=name:+N`, `AGBCC_FORCE`,
   `AGBCC_SPILL`, `CSE_NOCANON`, ... ) before changing C, then find C with the same
   effect. `try` scores several variant files of one hypothesis in one call.
   `probe`, `spill`, `hoist`, `giv`, `frame`, `life`, `vs`, `pins` cover the rest.
4. Changes interact: keep one `why` asked for unless it makes things worse, and stack
   the next. Matches usually take two or three together.
5. A long search: `build/venv/bin/python -m tools.matchsearch init build/matchsearch/FUNC
   SRC FUNC` starts a persistent store; `propose` complete C sources as hypotheses and
   `request` diagnoses, moves and the frontier ([tools/matchsearch/README.md](../tools/matchsearch/README.md)).
   Keep using the store for the function; it is what a later session resumes from.
6. On MATCH: `scope.py land FUNC [--name Prefix_Action]` (from a `new` workspace), or
   in a subsystem run `campaign.py land FUNC .`. Either merges into the unit, runs
   `make format` and checks the unit, and refuses a match that adds pins or barriers
   unless given `--allow-pins` (then it adds the concession marker). Commit one
   function per commit (`Match FUNC`).
7. Pins in an existing match (phase 3): `scope.py FILE.c pins FUNC` gives the cost of
   removing each, alone and grouped, and writes `FUNC.no_pins.c` with all of them gone;
   rematch from that draft with the loop above (the free removals `tools/depin.py` made
   are used up). Removing the last pin of a unit also removes its concession marker.

The compiler facts scope has established are in [tools/scope/README.md](../tools/scope/README.md),
section "agbcc facts established with scope": grep it when a difference looks familiar.

## When stuck

scope is the main tool, not a cage. Use whatever helps, and write down what worked:

* [external/eds/matching-tricks.md](external/eds/matching-tricks.md) and
  [compiler-flags.md](external/eds/compiler-flags.md): the Yu-Gi-Oh! EDS decomp's catalog
  of GCC 2.95 tricks (same middle end; [what carries over](external/eds/README.md)).
* [AGBCC_TIPS.md](AGBCC_TIPS.md): the pre-scope patterns (struct access, flag helpers,
  typed zeros, masks, signedness...). [AGBCC_RULES.md](AGBCC_RULES.md): why agbcc chose it.
* Register allocation: `tools/rasolve.py FILE.c FUNC` (solves inside the compiler, then
  names a C change), `tools/regsolve.py`, `tools/autosolve.py` over many functions;
  [REGALLOC.md](REGALLOC.md).
* `tools/fix.py FILE.c FUNC --nonmatching --budget 120` compiles known spellings for the
  first divergence; `tools/hint.py` explains one decision. The permuter:
  `tools/permute.py` ([PERMUTER.md](PERMUTER.md)). 500+ instruction functions:
  [BIG_FUNCTIONS.md](BIG_FUNCTIONS.md).
* A matched relative's C (`scope.py like`, `tools/relatives.py --c`), or rewriting the
  function from the ROM instead of patching the draft.
* A private inline helper that copies a shared one: `tools/shared_inline.py FILE.c` (or
  `--queue QUEUE.md`) lists each static inline that resembles a header's. A pinned private
  copy of the display-sequence step is common; calling `PlayerCue_StepSequence*` or the
  object's header step instead dropped every pin in AxeArmor_Update, Ooze_BeginAttack and
  VulcanCannon_InitializeFromScript.

What does not count as diagnosis: scripts that sweep C spellings blindly. Every variant
should test a hypothesis that scope's output gave you. When a hunk cannot be explained,
that is a scope gap: record it (below) so the tool gets better.

## Rules

* Matching means byte-identical, with the stock compiler. **No hand-written instructions
  in `asm()`** and no compiler overrides, ever: scope's knobs (`AGBCC_PRI`, `AGBCC_SPILL`,
  ...) find a mechanism, and the landed C must match without them. Register pins and empty
  `asm("")` barriers only as above, with `--allow-pins`; the unit carries
  `// MATCHING_CONCESSION: register-pinning` and `progress.py` reports it under
  With concessions. Take pins out of a unit you touch.
* An empty `do { } while (0);` counts as a barrier. The unused `DEBUG_NOP()`
  definition has been removed; the scanner still rejects its reintroduction.
  Empty-loop notes end the first cse pass
  and weight register refs the way a barrier does. A statement macro wrapped in
  `do { ... } while (0)` with a body is ordinary C only when the original plausibly had
  it, and the usual evidence is that several functions share it (twins computing the same
  thing). One used at a single site, written only to double its statement's refs, is a
  priority knob: the tools count it as a barrier (`tools/statement_macros.py`) and land
  refuses it without `--allow-pins`. An empty one is accepted as ordinary C
  only with evidence that the original had a compiled-out macro at that spot, for example
  the same statement in every caller of a shared helper. The tools count it and land
  refuses it without `--allow-pins`.
* An `if` whose body the original compiled out is written with `DEBUG_PRINT()`
  (`include/debug.h`, expands to nothing): `if (TakeFlag(f)) { DEBUG_PRINT(); }`. Matched
  code has 13 such sites, nearly all on `Take*` flag calls. Use it only where the original
  plausibly logged something: the condition is a call or a test worth reporting. An `if`
  with a bare empty body (`{ }` or `;`) is a fence; the tools count it as a barrier and
  land refuses it without `--allow-pins`.
* `tools/concessions.py` is the list of concession kinds the tools count; `progress.py`,
  `scope.py land` and decomp.dev all read it. Besides the forms above it counts a volatile local
  (`volatile u32 zero`, `T *volatile p`, `*(volatile T *)&x`), a second prototype for a
  function through `extern ... asm("Symbol")`, a `// CFLAGS:` line other than the default
  flags, and a constant byte offset where a struct field belongs (`*(u16 *)((u8 *)p + 0x172)`;
  give the struct the field instead). A function with any concession scores the share of its lines without one, so it
  counts as matched on decomp.dev only when it has none.
* The judgment-call kinds (`debug-nop`, `empty-loop`, `empty-if`, `single-use-macro`,
  `volatile`, `alias`, `cflags`, `raw-offset`) can be excused where the original plausibly had them, like a
  linter exception: a comment on the same line, or alone on the line above, naming the kind
  and the reason, e.g. `DEBUG_NOP();  // concession-ok(debug-nop): <evidence the original had
  a compiled-out hook here>`. Pins and asm barriers can never be excused.
  tests/test_concessions.py rejects an allow comment with no reason, an unknown kind or
  nothing to excuse. Give real evidence (the same hook in every twin, a debug string nearby),
  not "it matches".
* A `goto` loop is ordinary C, accepted for now where loop.c would rewrite the structured
  form (a counter reversed to count down, for example); phase 4 revisits them. So is a
  non-void function that falls off the end, leaving its argument in r0, when the ROM does
  that.
* The SDK's `SystemCall(n)` (`include/gba/syscall.h`) is the one inline assembly that
  counts as ordinary C: the original authors wrote it that way.
* No selector macros: a `#define` a file sets before including a shared header to change
  the header's code. Shared code is a shared inline helper or macro the callers use as is.
* Nonmatching C on `main` only as a guarded draft:
  ```c
  #ifdef NONMATCHING
  // fuzzy: 96.5%
  int Foo(struct Object *p) { ... }
  #else
  INCLUDE_ASM("asm/nonmatching", sub_XXXXXXXX);
  #endif
  ```
  `tools/check.py FILE --nonmatching --record` writes the `// fuzzy:` line;
  `scope.py land FUNC --nonmatching` does the same for a workspace.
* Calls that rely on a leftover register (a call passing fewer arguments than the callee
  takes, or a non-void function falling off the end while its caller uses the result):
  first write the missing argument or return with the value the register holds there and
  run `tools/check.py`; if it still matches, the original wrote it, so keep it as plain
  source. If it does not match, the original really relied on it (undefined behavior that
  happens to work on the GBA): keep the matching form and add the fix under pret's
  convention, with a comment naming the register value the hardware inherits:
  ```c
  #ifdef UBFIX
      Foo(p, angle); // r1 still holds angle here on hardware
  #else
      Foo(p);
  #endif
  ```
  The matching build never defines `UBFIX`; the source port (`port/build_game.py`) does.
  It is never a way to steer matching. The port build stops on a short call it finds
  (`build/port/game/padded_calls.txt`).
* No data definitions in drafts (initialized globals, `static const` tables, string
  literals): reference the ROM labels that exist. agbcc is C89 (declarations first).
* Moving a table into its unit (a matched unit, not a draft) follows the rules in HANDOFF.md
  "What 2026-12-09 established": `.data` from `08603300` on is non-const, a const table goes
  right after its last reader, function addresses are written as function names, and the
  range goes in `symbols/c_rodata.csv`. Before each push of a data move: `make -j4`
  (`build/boktai3.gba: OK`), `make shifttest` (35/35), `tools/progress.py --markdown
  PROGRESS.md` (not committed) then `port/build_game.py`, `make port-verify`, the
  `axe-3998-sword-and-orbit` control (`tools/portcov/rebuild.py --entry-only --fresh --only
  axe-3998-sword-and-orbit`), `tools/test_all.py`, `symbols/data_roundtrip.csv` regenerated,
  and no new `tools/concessions.py` finding on a changed unit (notes/rodata6_2026-12-09.md).
* One translation unit per change; a unit is a contiguous run of functions in ROM order.
* Names: `Prefix_Action`, one prefix per object (`scope.py rename`, `land --name`).
  Provisional names are welcome; mark guesses `confidence=low`.
* Comments in C stand alone: say what the code does, never what you tried.

## Linter warnings

Read the [flag-order survey](../notes/flag-accessors_2026-11-25.md) before moving a mask.
A Thumb mask load preceding the field load also comes from a local or a macro temporary.
Check the owning type, field, operation and independent callers. Compare plain C in the
same unit. Recover a repeated domain operation once on its owner. Keep an unresolved
local visible when the only evidence is instruction order. A fixed object whose address
is consumed, such as a CpuSet fill source, can carry an evidence-backed annotation.

Use the steering-debt subtotal to compare patches. It charges a parked constant by uses
and charges unresolved bit-operation arguments at each call, even when another caller
passes a runtime value. A transfer warning from land asks for source evidence. The
combined pause query and reviewed typed tracking operations are documented exceptions.
A fixed-mask inline that binds a constant and performs exactly one such operation
gets the same treatment as its parameterized form.

`python3 tools/concessions.py [FILE...]` reports errors (pins, barriers and the other scored
kinds) and warnings (C a person plausibly would not write; the kinds are in its docstring).
Errors stay at zero. Warnings go down, and a change adds none: `scope.py land` prints the
ones a match adds.

A warning is a question: would the original authors have written this? Usually the answer is
no, and the fix is rarely local, because the steering form compensates for a draft whose
structure differs from the original somewhere else. A single-pass loop or a statement
expression is usually a macro to name in the header that owns the concept; a `zero` local is
usually a missing type or a struct assignment; read the matched siblings.

When the answer is yes, silence it like a linter warning:

```c
union { s32 word; s16 half[2]; } pos;  // concession-ok(local-union): 16.16 fixed point, read as a word and as its integer half
```

The reason is a claim about the original source, with the evidence (an SDK macro, a sibling
that does the same without steering, the libgcc source). A reason about the compiler
(registers, allocation, "to match") is an admission and the linter rejects it. If that is the
only reason there is, the warning stays.

Moving steering behind a helper does not hide it. These kinds are reported at each call
(`helper_sites` in `tools/concessions.py`): `selector-param` (a constant argument the inline only
tests, `if (style == GRAB)`), `store-helper` (a helper or macro that only stores through a pointer,
`GameState_Store`), `field-address` (a helper that hands back `&arg->member`) and
`single-use-predicate` (a unit's own 0/1 predicate with one call). `empty-loop-body` reports a
counting loop with nothing, or only `DEBUG_PRINT();`, in its body. A `concession-ok(kind)` at a
helper's definition excuses all its calls, with the same rule for reasons.

If you find a steering form the linter does not report, add a kind (its own commit, a test
with the legitimate look-alike, counts before and after). Prefer detection from what the
compiler does (`tools/deadcode.py`) over a regex.

### Review standard

Every claimed fix is read by an independent reviewer, and a dodge is reverted. A dodge hides the
steering instead of removing it; the warning count falls but the C is no more natural. Three
patterns from the 2026-12-09 reviews:

* **A renamed constant parameter** (natreview-a): `NidhoggrDuel_StartActionMode` had a `zero`
  parameter; renaming it `index` silenced the warning, but all 25 callers pass 0.
* **A helper that only carries a constant** (natreview-b): `StateActor_SetCommandState(p, 1)`
  replaced plain stores, but every caller passes 1. Its only job was to make the 1 an inline
  argument.
* **Two styles on one field** (helperreview): `flags |= 1` and `WordFlags_Set(1, &flags)` in the
  same function. The helper sits only where the compiler needed it.

A helper is a real operation when its callers pass different values, or it mirrors an existing
operation whose arguments vary (a vector setter called with varying x and y is fine). An excuse
must name evidence about the original source: natreview-b rejected a `concession-ok` on a
zeroing local because the SDK's `ZeroFill8` matches. When no plain C matches, write a residue
row (`notes/review/residue/*.tsv`: function, kind, the blocking compiler decision, what was
tried) instead of a dodge.

### Mechanical cleanups

Three tools make the edits that need no judgment, each keeping a change only when
`tools/check.py` still reports MATCH, agbcc prints no new warning and the unit's NONMATCHING
drafts still compile (`tools/keepcheck.py`); anything else is put back. Each takes units or
directories (default `src/`), skips `src/lib` and the paths in `--skip FILE` (default
`build/skip_files.txt`), never edits a header or a NONMATCHING draft, has `--dry-run`, and
prints a review list (`--report FILE` appends it to a file). Run them on the units you are about
to clean, before reading warnings by hand, in this order:

* `tools/inline_twins.py`: a private `static inline` helper, or a struct, that is an exact copy
  of one in `include/` gives way to the shared one (calls renamed, header included). Run it
  first, and again after you add a helper to a header. Object-specific twins need a shared name,
  an owning subsystem, or a header the unit already sees. Near twins (same body, another parameter
  order or type) and structs with the same members under another name are listed, not changed:
  decide those by reading them.
* `tools/rawfield.py`: `*(u16 *)((u8 *)actor + 0x2D0)`, `(u8 *)p + 0x120` passed to a call and
  the like become member accesses when the base's declared type has a member of that type at
  that offset (layouts from the compiler, as `tools/struct_views.py` reads them). A named address
  can retain its original cast when the receiving declaration needs it. Run it after a header
  gains members. The "no member at" rows say where a struct is still missing one.
* `tools/fold_literals.py`: a `literal-local` or `const-local` read exactly once is written in
  place (`u32 mask = 0x40; f & mask` becomes `f & 0x40`). A local read more than once is left
  for you.

Use the field and call-site evidence above when considering an accessor.

For type recovery across units, run `build/venv/bin/python tools/structfamilies.py`. It
leaves the source tree alone and writes the top 50 families and embedded-object observations to
`build/structfamilies/REPORT.md`, with the complete catalog in `families.json` in the same
directory. Pass source paths or directories for a smaller scan. Inspect any family with
`tools/structfamilies.py --family FAMILY`, using the ID in the report. A family needs compatible
compiler-measured storage plus evidence from calls, a RAM object, or a report unit. Check the
evidence before applying a family with only report-unit or shared-parameter support. Return
observations compare direct calls with the callee's measured result type, which can expose
different declarations of the same allocator.

Two supported parent declarations can provide evidence for a child family when both embed
compatible private types. A typed handoff can support a renamed slot with the same span and
agreeing child fields. The merger can declare equivalent private children from the same slot
alongside their parent. It can also place a shared child in opaque storage when independent
typed calls identify one size-checked candidate. Where the preview still reports a private
type dependency, merge the child first and rescan its users.
For a focused rescan, pass the parent source paths and repeat `--shared-header include/PATH.h`
for the known shared types. Write the focused catalog with `--out build/structfamilies/focus`
and give its `families.json` to `structmerge.py --catalog`. The report identifies the restricted
header scope.

`build/venv/bin/python tools/structmerge.py FAMILY` previews the shared type and source
proposals. Distinct ROM functions that load an offset vote on its width and extension. The type
used by the most copies breaks ties, and the name comes from the most specific copy. The header
marks uncertain choices, checks the total size, and leaves unnamed bytes as padding. Use
`--name TAG` or `--header include/PATH.h` to choose another destination, or
`--use-shared 'struct TAG'` to adopt a related type listed in the report. The merger
remeasures that header and its included definitions with agbcc before planning a rewrite.
Rescan if it reports layout drift. For a reviewed pointer-only view of the same allocation,
`--allow-prefix` permits a larger existing type with the same alignment. The rewrite checks
for by-value uses, size queries, and pointer stride before compiling the candidate.
Use `--size` and `--member-type` to select a measured layout when one family contains
distinct representations. A selected view can retain an embedded word when callers take
its address, while a flat bitfield view can serve the callers that only use coordinates.

The generated header can retain byte-aligned bitfields that occupy whole bytes. The compiler
probe checks each emitted bitfield's position and width. Sub-byte fields need an allocation-group
review before the tool can generate a header for them.

An aggregate layout conflict lists the direct declarations alongside the flattened field votes.
When an explicit union and a different aggregate cover the same measured span, the merger can
preserve both in a named union and rewrite uses through their respective members. It can also
map literal array indexes to named scalar fields at the same offsets.

Add `--apply` in a writable worker checkout to try the proposals. Each unit goes through
`keepcheck.py`, and the tool checks every dependent of a newly written header. The output
lists units held back by layout changes, ambiguous member uses, or compiler differences.
After adopting a type, run `rawfield.py` on its users and test the parked constants separately.
Rescan after moving source files or editing a family. Use `-j 2` to limit the scanner and
header-dependent checks while sharing a machine.

## Recording what you learned

* Per function: what `why` said and which C change it led to; what still differs and
  the diagnosis; **where scope's output was confusing, wrong or missing, and what
  would have saved you time**. In a subsystem run this is `build/scope/campaign/FUNC/REPORT.md`;
  the coordinator folds the gaps into [tools/scope/README.md](../tools/scope/README.md) "Gaps".
* Batch summaries go in `notes/TOPIC_YYYY-MM-DD.md` with a `Tags:` line, then
  `python3 tools/docindex.py`. HANDOFF.md says how to record a batch.
* A bug of the original game (an `UBFIX` you add, a NULL read, an overflow, an unreachable
  state) gets an entry in [BUGS.md](BUGS.md), in its format; `python3 tools/buglist.py` checks
  the names. Port-only bugs go in your note instead.
