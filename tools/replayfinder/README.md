# Replayfinder

Find recorded scenarios for a C symbol or ROM address, inspect the evidence, and plan a suite for a change. Replayfinder reads local reports. It never runs a game.

## Install and open

Place this directory at `tools/replayfinder/` in a checkout with the tracked coverage reports, source, recipes and `PROGRESS.json`. Use the project Python environment and Node 18 or newer. No extra packages or server are needed. Run from the repository root.

```sh
P=build/venv/bin/python
S=tools/replayfinder
RF=$S/replayfinder.py
OUT=build/replayfinder
$P -B "$RF" build "$OUT/index.html"
```

Open the file directly in a browser with gzip `DecompressionStream`. Press `/` to search and `?` for the guide. The page contains archived inputs and any imported timing. Keep it and all exports local under `build/`. Only distribute source.

## CLI

```sh
$P -B "$RF" --snapshot "$OUT/index.html" search Skeleton
$P -B "$RF" --snapshot "$OUT/index.html" find 0x080BD1F1 --json
$P -B "$RF" --snapshot "$OUT/index.html" together Skeleton_UpdateDefeat --avoid Player_AddExperience
$P -B "$RF" --snapshot "$OUT/index.html" plan src/effects/bat_flock.c Skeleton_UpdateDefeat Player_AddExperience --json > "$OUT/suite.json"
```

Use `--root PATH` before the subcommand to read a different checkout. To include first ticks, build with `--digest FILE` before `build` using an original [portcov](../portcov/README.md) digest from the same inputs. Rebuild older pages from the original digest to restore review fields. The browser can also load compatible timing in memory. Use `together A B --ordered` for strictly increasing measured first ticks.

Paste names, addresses, paths, headers or a unified diff into Test suite, or use `plan --list FILE`. Diff coordinates refer to the indexed new tree. Header consumers and C references are estimates. Ambiguous edits can expand to whole files.

- `plan` defaults to ledger witnesses plus paired entries. Use `--policy ledger`, `--policy linked` or `--policy entry` to change the threshold. Unknown durations require `--objective runs` without a budget.
- `compare SUITE.json DIGEST.json` checks measured targets against a saved plan. Use your current catalog to detect changed archive hashes and intervals. Exit 1 indicates invalid input or a stale plan. Exit 2 indicates no runs or a missing or differing comparison. Tick shifts are reported separately. Inspect plan gaps even when comparison succeeds.
- `export ID` writes archived JSON to stdout. Add `--recorder` for supported controller streams. Follow the printed instructions and [recorder setup](../recorder/README.md). Hardware schedules can differ.
- Copied replay commands require portcov prerequisites, may build and run both engines, and overwrite partial reports and `build/portcov/replayfinder-digest.json`.

## Study limits

Only digest runs have first ticks. These zero-based port poll boundaries can differ from hook frames. ROM entry membership spans the full run, even when a staged observation closes early. Paired entries require the port entry by that close, ROM membership, a matching reviewed interval and no listed exclusion. Linked reviews remain separate. Raw entries and static leads establish no agreement. A digest lacks recipe and executable hashes. A matching projection alone cannot authenticate either or grant new ledger credit.

The planner minimizes full-run polls or launches for up to 16 eligible targets without a budget. Larger or budgeted plans use a greedy heuristic that can miss a feasible cover. Build time, controls and retries are excluded.

## Tests

After building the page, run the following from the repository root. The Node harness exercises page interactions without checking visual layout.

```sh
node "$S/tests/regression.js"
node "$S/tests/planner.js"
$P -B "$S/tests/workflows.py" . "$OUT"
node "$S/test.js" . "$OUT/index.html"
```

For a page built with a digest, optionally run `node "$S/tests/reference.js" "$OUT/index.html" PARTIAL_DIR [PORT_PACKAGE]` against the matching `digest.json` and `ledger.tsv`. The optional directory contains `game/game.wasm`, `game/trace.json`, `types.json` and `symbols.json`. This checks the module and mappings without instantiation.
