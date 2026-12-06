# Ledger rebuild, controls and rebuild speed (2026-12-06)

Tags: #port #coverage #tooling

Branch `claude/wk-ledger2`. All figures are measured; runs at `nice -n 10`, `-j4`,
947 recipes (944 before the audit merge).

## Figures

| Ledger | C progress with agreement | Ordinary | Staged | Symbols agreed / entered |
|---|---:|---:|---:|---:|
| Committed before this lane (93048b1f2c) | 6,855 | 6,645 | 210 | 6,750 / 7,963 |
| Run A: full `--fresh` rebuild, stepped harness | 6,858 | 6,690 | 168 | 6,753 / 7,989 |
| Final (run D, controls enforced) | 7,606 | 7,248 | 358 | 7,474 / 8,006 |

The jump from A to the final ledger comes mostly from the reviewed outcomes main gained
between the two runs (the wk-audit merge brought main up to 4c3889f34d).

Corrections to the expected figures:

* The six `pilot-hresvelgr` differences are gone (run A).
* The "about 197 functions from staged runs" were not credited in run A: 172 staged
  recipes matched but had no reviewed outcome, and the ledger requires one
  ([ledger integrity](ledger-integrity_2026-12-06.md)). Staged credit rose later as
  reviewed outcomes landed on main.
* The bank `bankNNNN-continue` recipes mostly fail the load-only control (below).

## Outcome-audit controls in the ledger

`tools/portcov/rebuild.py` runs `tools/portcov/tests/outcome_audit.mjs` (port side) for
every strict, reviewed movie recipe:

* (a) The closing predicate is false at poll 0 and true at the close.
* B1 (load only) for every `expectedOutcome` or actor outcome.
* B2 (stage commands omitted) for every recipe with commands.

The results are cached by the recipe's run key plus the audit, projection and measure
sources. A failing recipe earns no credit and is listed with its reason under
"Uncredited strict intervals". The reading verdicts (`outcome_audit_c.json`, `fail`)
withhold credit while the recipe file's git blob is the one that was read.

The 33 control runs that errored (`Unsupported witness fields`) were stage witnesses that
close on a game object (sceneBody 21, storedEnergy 8, stageIcon 2, warpCircleLift,
headForeground, pileDriverSprite). `measure.mjs` now exports `witnessValue`, the same
projections `checkWitness` compares, and the audit reads them at poll 0 and at the close.
The --rom mode of the audit does not dump them.

Result: 329 pass, 58 fail (all on the load-only control), 0 errors; 24 withheld on
reading. 128 C-progress functions are witnessed only by the 73 withheld recipes. The
largest per recipe:

* link-session-record-menu 29 (control)
* lane9-data-cancel 28 (control)
* reachability-screamer-defeat 20 (reading)
* reachability-coffin-bike-fairy-tail/mine/spread/sidewinder 18/13/12/4 (reading)

## The BIOS-window regression on main

The regression is confirmed: `lane9-link-unlock-fresh-save`, `lane9-eeprom-reload`,
`lifeless-town-reset-outcome`, `checkpoint/lifeless-town-reset` and `sound-test-menu`
match the ROM again with the window disabled. After the soft reset the port looped in the
RFU stop-mode path (AgbRFU_SoftReset / rfu_REQ_stopMode entered at poll 1690, no further
polls). It read gSTWIStatus through NULL, and its null stores persisted once page 0 was
writable.

Fix: the window is withdrawn (`port/game/game.c` restored to 411be4074b^). The staged
6913, 1E93, CCD3 and DFDC then differ from the ROM again. A later fix could model mGBA's
HLE prefetch values (E3A02004 after an SWI, E55EC002 after an IRQ return) and drop null
stores. That is not done.

## The menu-creator traps and the untraced ROM errors

* The port now declares 4 GiB of wasm memory, so wild addresses read zero instead of
  trapping (max RSS 189 to 262 MB on staged/2687). The ROM space beyond the cartridge
  reads as GamePak open bus (`port_load_rom`).
* staged/2687 and sound-test-menu now match.
* The other eight (0BFE, 3A31, 5CBB, 648F, 96CD, A67B, B0BC, F86E) are traced on the ROM:
  Script_ExecuteBlock (0821AF3C to 0821AF5E) spins on byte DD read from 097DBDBA,
  GamePak open bus beyond the 16 MiB ROM. The original interpreter loops forever on that
  opcode nibble. B0BC was confirmed with a branch-mode diag harness (after 602 of
  889 ticks). With the open-bus fill the port hangs the same way.
* These scenarios call menu creators with arguments the game never supplies. They need
  different staging, not a ledger change.
* The Mummy/Ratatosk matches: the testbench regression test now uses Sword (DB8D). The
  Mummy differs since the window was withdrawn.

## Rebuild speed

| Run | Change | Wall | User CPU |
|---|---|---:|---:|
| A | `--fresh`, stepped trace | 38:20 | 9,352 s |
| B | `--fresh`, branch trace | 33:17 | 7,911 s |
| C | port changed, ROM cache warm | 22:42 | 5,661 s |
| D | measure.mjs changed, ROM cache warm | 21:40 | 5,496 s |
| E | nothing changed | 4:31 | 1,056 s |

* **Branch trace.** The harness hooks `setActiveRegion` (every PC write) and runs whole
  frames (`BOKTAI3_EXEC_BRANCHES`, on by default). ROM time fell from 6,871 s to 4,473 s.
  A vs B entries were identical on every recipe whose port run was unchanged.
* **Per-unit reuse** (`Reuse` in rebuild.py). A port rebuild keeps a recipe's earlier
  results when its module digest and the code digests of every src unit it entered are
  unchanged. Block hits are remapped per function. Run E reused 931 of 947 recipes.
* **The rest of a warm rebuild.** The 16 menu hangs each wait out a 65 s wall-clock timeout
  and are not cached, because a wall-clock hang is not a deterministic result. t77 takes
  220 s and was not reused.
* Only 34% of movie frames are shared prefixes, so prefix sharing was not pursued.

## Open

* The 16 hang recipes: restage them, or give the port a deterministic hang verdict (a
  poll budget instead of wall time) so they can be cached.
* t77 is the long pole (809 s cold, 220 s warm) and is not reused; find out why.
* example/script-and-c gives status error on the port; not investigated.
* `claude/wk-pilot-a` conflicts with main in 29 `pilot-*` recipe outcomes; both sides
  added reviewed outcomes. Not merged here: the recipe owners must resolve it.
  `claude/wk-outcomes-b` and `claude/wk-front-a` were not pushed at 04:19.
