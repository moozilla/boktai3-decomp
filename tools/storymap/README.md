# Storymap

Explore Boktai 3 script decisions offline. Find a field, inspect a writer, and follow the conditions, callbacks and scene links that could reach it. Compare two checkpoints or change inputs in B to test a hypothesis. Every site links back to its GCL packet.

## Install and generate

Use the repository Python environment and your own verified Japanese U33J `baserom.gba` (or set `BOKTAI3_ROM`). The generator uses the checkout’s decoders and labels. No ROM rebuild, web server or extra packages are needed. Run from the repository root.

```sh
nice -n 19 build/venv/bin/python -B tools/storymap/build.py
```

Open `build/storymap/index.html` directly in a current browser with `DecompressionStream` support. Try **Candle shutter** and apply suggested inputs in B. **Open saves** accepts local 8 KiB EEPROM files and shows copies with valid checksums and script timestamp. Edits stay in memory.

**Keep generated files and query results local.** They contain decoded game data and may contain checkpoint values. Distribute only the source directory.

## CLI

`build.py --help` lists options. Use `--root DIR` for an alternate checkout, `--out FILE` for HTML and `--json FILE` for a machine-readable index. Add `--no-html` for JSON only. Optional `--bank DIR` projects scalar values from numbered `.sav` files, taking the first valid copy in A, B order. Checkpoints are listed in filename order.

Node 18+ can query either output without running the page. Use one-based procedure IDs, eight-digit hexadecimal packet addresses, typed field keys and exact checkpoint IDs from `summary`.

```sh
page=build/storymap/index.html
nice -n 19 node tools/storymap/query.cjs "$page" summary
nice -n 19 node tools/storymap/query.cjs "$page" proc 2566
nice -n 19 node tools/storymap/query.cjs "$page" field r708:0x3c:t1
nice -n 19 node tools/storymap/query.cjs "$page" routes 08E09BA5
# With a bank containing these IDs
nice -n 19 node tools/storymap/query.cjs "$page" compare 0014 0015
nice -n 19 node tools/storymap/query.cjs "$page" trace 08E4B089 0014
```

## Study limits

- Snapshot comparisons evaluate each predicate **if reached**. Missing locals, arguments, calculated indices and native results can stay unknown. Callback arguments start unknown. Live state can differ from a save.
- Scene labels may be inferred. Routes are ranked examples, with up to five displayed. Downstream and trace views show one example per site. A missing trail cannot rule out a path.
- Each state link tries one saved write in isolation, up to two links. The solver tries up to three edits for one test. Joint writes, earlier effects, movement, timing and overlapping typed views are outside this model.
- Native output modeling covers `7935` sequential writes and the unknown results of `1E6E` and `39C6`. Cells identified only by bulk writes are navigable and excluded from snapshot projections. Other native commands can have unmodeled effects.

## Tests

Run the graph regressions without a ROM. For integration checks use the same checkout as the generator and freshly generated HTML.

```sh
nice -n 19 node tools/storymap/test_graph.cjs
nice -n 19 build/venv/bin/python -B tools/storymap/test_build.py -v
nice -n 19 node tools/storymap/test.cjs build/storymap/index.html
```

`tools/test_all.py` runs `test_build.py` and, through `test_storymap.mjs`, the graph regressions.

To check EEPROM decoding, add `--bank build/saves` to generation and Python tests, then pass `build/saves` after the HTML path to the Node test. It compares both decoders and corrupts copies in memory. The packaged-page test uses a minimal DOM and checks navigation without testing visual layout.
