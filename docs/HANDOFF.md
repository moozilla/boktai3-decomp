# Handoff: current state and how to continue

Tags: #process

The entry point for a new agent or a thread after compaction. Read this file and
[ROADMAP.md](ROADMAP.md), then [docs/WORKER.md](WORKER.md) and [tools/scope/WORKER.md](../tools/scope/WORKER.md) before
matching. Everything else is looked up, not read: [docs/INDEX.md](INDEX.md) maps every doc
by topic, and `python3 tools/docindex.py ADDR` lists what has been written about a function.
Keep this file short and about the present. The previous version (with the October recent-work
list) is [history/HANDOFF_2026-10-23.md](history/HANDOFF_2026-10-23.md); older records are in
[docs/history/](history/README.md).

## The goal: four phases, aiming at the last one

[ROADMAP.md](ROADMAP.md) has the plan: (1) draft, done; (2) match, done;
(3) no concessions: 3a, nothing addressed to the compiler, done; 3b, no steering, current;
(4) cleanup, alongside 3b; plus the side
threads (RAM and data annotation, Studio, translation, tooling).

**Always aim for the final form.** When you touch a function, write C that matches
with no register pins, barriers or compiler overrides and reads like the original
authors wrote it. Pins and barriers are gone (phase 3a) and none comes back. The work now
(phase 3b) is the linter's warnings, `python3 tools/concessions.py`: errors go to zero,
warnings go down, and a change adds none (`scope.py land` prints the ones it adds).

**Work systematically, and stay until it matches.** Go through a subsystem in ROM order.
Don't sort for likely wins, and don't skip or defer the hard functions. Proving the
compiler decision that blocks a function is the halfway point; then find the C that
produces it. When an approach stops paying, change the approach or the tool, not the
function. A pinned match, or a holdout (best draft, note and matchsearch store, for a
stronger model), comes only after the extreme effort [WORKER.md](WORKER.md) "Stay on a function
until it matches" describes. Measure progress by exact matches and removed concessions,
not by fuzzy scores. Blind spelling sweeps don't count.

## Where things stand (2026-12-12)

Use [PROGRESS.md](../PROGRESS.md) for current totals, [DONE.md](DONE.md)
for the definition of each goal and [the December 12 record](history/2026-12-12.md)
for the source changes and validation. Earlier counts below are historical.
[DECISIONS.md](DECISIONS.md) contains provisional rulings.

* Every counted function matches. No unexcused scored concessions remain.
  For cleanup, start with `tools/done.py --list-target`. Read the surrounding
  code and inspect the generated behavior. Removing the warning alone does
  not settle whether the new C makes sense. Existing exemptions and the
  group B ceilings still need to be respected.
* For a register difference, try [Scope](../tools/scope/README.md) on a
  readable version. The address, ordering and reload checks test specific
  compiler decisions. Keep diagnostic settings out of the actual build.
* The non-script data and editable GCL rebuild. The script bank still
  has unexplained bytes and many unnamed arguments and conditions.
  See [the GCL tools](../tools/gclsubset/README.md) and the
  [English importer](../tools/trans/README.md).
* Use [Play and edit](../tools/studio/play/README.md) to find a room,
  hand control to a paired agent or trace a script into a running scene.
  A staged visit can expose a discrepancy even after its picture matches.
  Keep the [port ledger](../coverage/SUMMARY.md) separate from these
  experiments. The Dark Castle timing difference is still open.

### What 2026-12-09 established

* **Unit-owned data** (notes/rodata2 to rodata6_2026-12-09.md). A C unit defines the ROM tables
  it reads, and `symbols/c_rodata.csv` records the range it owns (`tools/build.py` links it
  there, `tools/check.py` compares it). Rules found:
  * The ROM below `08603300` is `.rodata`; from `08603300` on it is the units' `.data`
    (initialized non-const data). A `.data` table is non-const in C, so defining it never
    changes the readers' code. Making it `const` can (agbcc folds constant-index reads).
  * A const table is defined right after its last reader in the file; that is where the ROM
    order puts it. The readers above it keep an `extern` declaration.
  * A table of function addresses names the functions; `tools/check_rom_literals.py` (run by
    `make`) fails on any initializer equal to a function address, byte arrays included.
  * `tools/source_files.py` reads string copies, `__FILE__` names and table order to prove
    where original source files began and ended (`--unit FILE.c` for one unit). Merge units
    only when the data proves one file.
* **The stub test** (notes/stubtest_2026-12-09.md). `tools/portcov/stubtest.py` replays a
  recipe with one function stubbed out (`port/build_game.py --stub`; one build serves every
  function). A function counts as shown only if some compared sample changes; a stall or desync
  counts but is flagged. A function not shown goes into the recipe's `notShown` list. Verdicts
  are recorded with `tools/portcov/judged.py --record`, which stores the recipe's blob and a
  content fingerprint, so a renamed copy of a failed recipe still fails. `judged.py --check`
  must be clean before a ledger rebuild.
* **The review standard for rewrites** (notes/review/natreview-a, natreview-b and
  helperreview_2026-12-09.md). An independent reviewer reads every claimed fix. A rewrite is a
  dodge when it hides the steering instead of removing it: a `zero` parameter renamed and passed
  the same literal at every call; a new helper whose only job is to carry one constant; a
  function that uses a flag helper in one place and the plain operator on the same field next
  to it. A helper is a real operation when its callers pass different values, or it mirrors an
  existing operation whose arguments vary. Dodges are reverted. [WORKER.md](WORKER.md)
  "Review standard" has examples.

### Open lanes and their hand-offs

| Lane | Note | Next step |
|---|---|---|
| Unit-owned data | [rodata6](../notes/rodata6_2026-12-09.md) | `08604998` (4 unread bytes) stays in asm; the file-boundary table there lists where cuts may fall; split a unit only on proof |
| Ordinary-play recipes | [play13](../notes/play13_2026-12-09.md); play14 on branch `claude/wk-play14` | judge `pilot-white-forest-carmilla-blend`; rule on ImpactParticleGroup_UpdateFrozen as dead code; the Count's rematch route (play14 adds a story-loss fight to the pilot) |
| Ledger | [ledger10](../notes/ledger10_2026-12-09.md) | judge the recipes merged since (batches 90 and 92 are unjudged) and rebuild; record the continuous pilot's closing sample one poll later |
| Cutscene steps and dead code | [cutscene step audit](../notes/cx-step_2026-12-10.md) | close computed callback inputs to indexed writers and their scene ownership, then recheck the three cutscene receiver groups |
| Continuous playthrough | [pilot-continuous](../notes/pilot-continuous_2026-12-09.md) | head at story 80, 430,210 frames; carry on toward both endings |
| Linter errors | notes/lint-errors_2026-12-09.md on branch `claude/wk-lint-errors` (not merged) | merge its one fix and 19 residue rows; its five closest functions are listed in order |
| Flag helpers (decision 8) | [helperreview](../notes/review/helperreview_2026-12-09.md) | the owner rules on the 5 borderline functions; no new decision-8 call without a reviewer |

### Setup traps workers hit today

* **Stale ELF in the base clone.** `../b3-base` was built on 2026-12-06 and lacks names the
  tools look up now (`unknown symbol Input_UpdatePadStates`). Before stub tests, pilot tests or
  ledger work: `nice make -j4`, `make gen/code_sym.s`, then rebuild both port builds
  (`port/build_game.py`, `port/build_game.py --stub -j4`).
* **Saves and types for port-verify and the pilot.** `tools/assets/saves.py bank --make` (the
  pilot tests skip silently without `build/saves/`), `port/agent/gametypes.py -j4` (the pilot
  fails with `unknown symbol MessageWindow_ShowMessage` until it runs), and `saves.py bank --make
  build/portcov/bank` for solar recordings.
* **PROGRESS.json after unit merges.** `port/build_game.py` finds a function's unit through
  `PROGRESS.json`. After units are merged, regenerate it locally
  (`tools/progress.py --markdown PROGRESS.md`; do not commit it on a worker branch) before the
  port build, or the hooks point at units that no longer exist.
* **Script procedure numbers in older notes may be off by one.** Since 2026-12-10
  `tools/assets/gcx.py dis` headers print the call id (as calls and `gclview.py` use it) and
  the table slot after it (`proc 1212 (slot 1211, flag 0):`). Notes from before that which
  quote `gcx.py dis` headers give the slot, one lower than the id.

### Earlier threads still in use

* [SOURCE_LAYOUT.md](SOURCE_LAYOUT.md) maps the source directories and where new files go.
* [OBJECT_MODEL.md](OBJECT_MODEL.md) describes tasks, the registry actor and pool slots.
  Monsters derive from `struct RoomActor` or `struct ChaseActor`.
* The [flag-order survey](../notes/flag-accessors_2026-11-25.md) is the evidence behind
  accepting a shared flag operation; [hard-sites](../notes/hard-sites_2026-11-23.md) covers the
  `volatile` reads.
* The [frontier](../coverage/FRONTIER.md) ranks recipe candidates; the
  [pilot](../tools/pilot/README.md) plays bank saves and the continuous run with pad input.
* `make shifttest` compares 35 emulator screenshots after moving data; data that round-trips is
  tracked in [DATA_TRACKING.md](DATA_TRACKING.md).
* ARM code: `AnimSprite_QueuePiecesArm` matched through an instrumented ARM compiler
  ([notes/arm-08000430.md](../notes/arm-08000430.md)); scope compiles Thumb only.
* Older recent-work lists are in [docs/history/](history/README.md).

## The tools that matter now

| Tool | What |
|---|---|
| `tools/scope/scope.py` | the matching workbench: diff, `why`, knobs, `try`, `probe`, `pins`, `new`/`land`/`rename`. Spec and findings: [tools/scope/README.md](../tools/scope/README.md); loop: [tools/scope/WORKER.md](../tools/scope/WORKER.md) |
| `tools/matchsearch/` | persistent model-directed hypotheses, guarded moves, value constraints, diverse frontier, and compiler evidence ([README](../tools/matchsearch/README.md)) |
| `tools/scope/subsystem/` | a Codex worker per subsystem, each in its own worktree; committer, watcher, batch integration ([README](../tools/scope/subsystem/README.md)) |
| `tools/scope/campaign.py` | the per-function variant: one Codex worker per draft in the main checkout, landed by `campaign.py integrate` |
| `tools/check.py FILE.c` | exact check of one unit (`--nonmatching --record` scores a draft) |
| `tools/worktree.sh NAME`, `tools/base.sh` | a worker worktree in seconds, cloned from the built base `../b3-base` |
| `tools/progress.py` | PROGRESS.md / PROGRESS.json; `--list-pinned` |
| `tools/codex_quota.py [--floor N]` | Codex weekly quota left, from Codex's own session logs |
| `tools/relatives.py`, `rasolve.py`, `fix.py`, `hint.py`, `permute.py` | when stuck ([WORKER.md](WORKER.md) "When stuck") |
| `tools/docindex.py [ADDR / --tag T]` | who wrote about an address or topic |
| `tools/emu/harness`, `tools/studio/serve.py` | headless mGBA runs; the Studio (text, sprites, maps, actors, scripts) |
| [tools/testbench](../tools/testbench/README.md) | stage a scene, create actors, drive menus and scripts, and record function coverage and ROM replay results |

## Running workers

Multi-worker campaigns need the user's explicit go-ahead and a Codex quota floor the user
sets (`tools/codex_quota.py`). Codex (gpt-6.1-sol, reasoning high) does the bulk work;
a Claude session coordinates, reviews and integrates. Start small (one worker per subsystem),
measure usage for about 10 minutes, then scale. 16 workers used about 25 points of the
weekly quota per hour. Codex sessions die on transient capacity and 429 errors:
`tools/scope/subsystem/watch.sh` resumes them. The Codex sandbox cannot write `.git`, so
commits are made outside it (`committer.sh`).

Integration is batched: one commit per matched function on the worker branches. The
coordinator cherry-picks them onto one branch, reviews the diff (no hand-written
instructions, concession markers, no experiment notes in comments), runs one full `make`
(`build/boktai3.gba: OK`), regenerates PROGRESS (`python3 tools/progress.py --markdown PROGRESS.md`,
commit both files), then opens the PR and merges it.

## Standing preferences (the owner's)

* The phases and "aim for the final form" above. Pins heavily discouraged, never overrides.
* ROM order; no easy-first sorting; stay on a function until it matches (pinned matches
  and holdouts only after extreme effort); no per-function compile budgets; no blind spelling sweeps;
  never stop a run early.
* **Tooling first.** Every scope gap a worker hits is the next tool change. Workers
  report where scope was confusing, wrong or missing; fold that into
  tools/scope/README.md "Gaps" and fix the tool.
* **Over-explain.** The owner follows along to learn how decompilation works: say what you
  are doing and why, in plain terms.
* Batched integration; merge a batch PR right after opening it once the ROM build is OK.
  Tooling- and docs-only PRs skip the ROM build.
* Don't block on corpus-wide compile or equivalence sweeps; fix mismatches when they happen.
* Report progress as a percentage and percentage-point gain, bytes second; totals only in
  PROGRESS.md and the badges.
* Provisional names are welcome when marked tentative; don't block matching on naming.
* Never `rm -rf` (move to `~/.Trash`). US spelling. No personal information in commits
  (`tools/pii_check.py` runs in the hooks and CI).

## Setting up

The ROM is never committed (nor anything derived from it: `build/`, `gen/`, `extracted/`).
On the owner's Mac everything is set up: `baserom.gba`, `build/venv`, `build/tools`, `gen/`,
the built base `../b3-base`, scope's compiler in `build/scope/agbcc/`. On a fresh machine:

```
ln -s /path/to/rom.gba baserom.gba        # SHA-1 above (Japanese, U33J)
pip install -r requirements.txt            # plus arm-none-eabi binutils, cmake, libmgba
make setup      # gbadisasm (patched), agbcc, armips, permuter, emulator harness
make disasm     # ~15-20 min: gen/code.s, gen/code_sym.s, gen/data.s
make            # must print build/boktai3.gba: OK
sh tools/scope/build_agbcc.sh              # scope's instrumented agbcc
```

README.md has the macOS details.

## Editing the running game

Open [Live → Play and edit](../tools/studio/play/README.md) in Studio to load a
checkpoint and hand the game to a local agent over MCP. Select a sprite to reach
the C behind it. Save a frame before trying different inputs or actor edits.
The owner accepts staged runs as port evidence. Distinguish a port-only
experiment from a verified agreement with the ROM.

The owner also includes readable [GCL](../gcl/README.md) in the finish line.
Use `python3 -m tools.gclsubset check` for recompilation. Review what the
script means and how an edit affects the game separately. See [DONE.md](DONE.md).

## Beyond matching

The decomp serves the owner's translation and modding work. Those threads are documented
on their own: scripts are Konami GCL ([gcl/README.md](../gcl/README.md); readable views and
generated procedure names), cutscenes ([CUTSCENES.md](CUTSCENES.md)), saves and story
progress ([ENGINE.md](ENGINE.md) section 14, `tools/assets/saves.py`, `story.py`), assets
([ASSETS.md](ASSETS.md)), the Studio (`tools/studio/serve.py`), a showcase scene written
into a ROM copy (`tools/showcase/`), and the translation repo
[boktai3trans](https://github.com/moozilla/boktai3trans). Their open items are in
[history/HANDOFF_2026-10-23.md](history/HANDOFF_2026-10-23.md) ("Open work").

## Recording your work

* Per-batch details (what matched, what did not and why, the scope gaps hit) go in
  `notes/TOPIC_YYYY-MM-DD.md` with a `Tags:` line; subsystem knowledge in its `docs/` file
  (also with `Tags:`).
* A short dated summary goes at the top of the day's `docs/history/YYYY-MM-DD.md` with a
  `Tags:` line under its heading. Then update "Where things stand" here, replacing what it
  says rather than appending.
* Mention function addresses as 8-digit hex (`0821B858`) and ranges as `A–B`, so
  `docindex.py` and grep find them.
* Run `python3 tools/docindex.py` after adding or renaming docs.
