# Palette lab

A read-only workbench for answering a concrete editing question. If a color in the sprite palette pool changes, which decoded frames contain that exact slot, which animation keys point to them, and which code or survey records connect the sprite to the bank?

Studio already lists sprite candidates for a palette. This tool follows the color index through compositing. It separates pixels that would change from parts hidden under another part, previews several edits together, and links the result to the evidence for each assignment. Everything runs locally. It requires no server, emulator or ROM build.

## Generate the viewer

From the repository root, with the project's verified base ROM and Python environment including Pillow, run

```sh
nice -n 18 build/venv/bin/python -B tools/resourceimpact/impact.py build
```

Open `build/resourceimpact/index.html` directly in a modern browser with `DecompressionStream` support. All metadata, styles, code and compressed frame indices are in this one file. The generated page contains decoded game material. Keep it local under ignored `build/`. Only the generic source, documentation and synthetic tests in this directory belong in version control.

`--out build/other-name` chooses another directory under `build/`. Supply the same directory for subsequent commands. The generator refuses destinations outside that tree, directories beneath `src/`, and unrelated existing index pages.

The generator reads `data/sprite_palettes.csv` and the project's asset decoders. If present, `PROGRESS.json` supplies bounded function intervals and source paths. `build/centaur/sprite_pools.tsv` supplies previously recorded survey windows. `build/centaur/scenes.json` can label windows with map IDs. Use `--no-survey` to omit the local survey. The tracked variant catalog still contains historical runtime call evidence. The generator never initiates a capture.

## Try a change

1. Open the page to see a temporary recoloring. Choose **Reset bank** for the original, **Keep edit** to retain this sample, or change banks to discard an untouched sample. Editing the sample directly retains its visible colors. Undo and redo are available from the editor.
2. Choose an opaque color slot and drag its five-bit channels. A color picker and hex field also accept RGB input, quantized to the nearest representable value. The top strip on each changed swatch retains its original color. Slot zero stays transparent and the high bit is preserved.
3. **Compare** shows one representative source frame per assignment. **Pixel diff** leaves only changed pixels on the right. Each card's total covers all its source frames, once per record. Open the card to inspect a frame, jump to the next affected frame, follow sequence references, or pick a decoded pixel to select its actual bank and slot.
4. **Evidence** lists structural defaults, recorded requests, symbolic traces, script options and constant call pairs. The bank list accepts a decimal bank, four-digit sprite hash, caller name, address, `scene N`, `map HASH`, or `key HASH` for an animation sequence ID. Press `/` to search.
5. **Scenes** groups logged requests by survey window. The window selector shows the warp target and map ID if available. Select another bank requested during that window to inspect it. A source-frame example is selected by pixel coverage. The log does not identify the displayed frame.
6. **All edits** merges changed part banks for each sprite package. A large sprite can be assigned only one bank at a time, so its alternatives have separate previews. Selecting an individual bank isolates its changes from other banks.
7. **Save plan** downloads the proposed numeric edits. **Load plan** validates the entire file before replacing unsaved changes. Undo restores the prior preview. Reloading the page otherwise loses local state. The tool has no ROM write operation.

The page accepts URL fragments. `#bank=N` opens an unedited bank. Add `&look=tidal`, `&look=ember`, or `&look=orchid` for a temporary preset. `&slot=S&color=RRGGBB` previews a specific color. `&record=R&frame=F` opens a zero-based record and frame if linked. `&tab=windows&scene=N` selects a survey window. If this bank has other local windows but the requested one is missing, the viewer identifies the replacement. Record numbers depend on archive order.

## Query the same evidence without a browser

```sh
nice -n 18 build/venv/bin/python -B tools/resourceimpact/impact.py inspect
nice -n 18 build/venv/bin/python -B tools/resourceimpact/impact.py inspect --bank 75 --slot 6
nice -n 18 build/venv/bin/python -B tools/resourceimpact/impact.py check-plan --plan build/palette-edits.json
```

`inspect` without a bank prints the index inventory. `--slot` requires `--bank`. Use `--no-survey` only when generating the page. With a bank it returns one row per assignment, including zero-impact rows. Omitting the slot includes all opaque slots. `check-plan` reports the union of edited slots **per assignment**. Package frames touching several changed banks may appear in multiple CLI rows. Use the viewer's combined preview for distinct package frames. If a requested bank has no indexed assignments, the CLI warns on stderr. The JSON contains only assignments. An absent bank can still have runtime consumers. The CLI uses the generated page as its snapshot, so rebuild after changing the inputs.

A plan contains a `format` of `resourceimpact.palette.v1`, `base` holding the exact base ROM SHA-1, and `changes` as an array of `[bank, slot, originalWord, proposedWord]` rows. Values are unsigned integers. Duplicate slots, unchanged rows, transparent slots, protected-bit changes, incorrect originals, wrong digests and out-of-range values fail validation. The plan contains no frame data. Keep personal edit plans local.

## Evidence and limits

- **Decoded fact.** The palette pool is selected by `AnimData_InitPalettePool`. Each bank has 16 little-endian halfwords. The address of slot S in bank B is the pool's data address plus `32*B + 2*S`. RGB occupies bits 0–4, 5–9 and 10–14. The workbench passes palette-index colors through the existing `BigSprites.render` and `Package.render`. Only the final visible source pixel contributes to a histogram. Distinct slots remain distinct even if their original RGB values match.
- **ROM default.** Large frame records supply a default bank. The game loads the startup resource in `src/engine/AgbMain.c`. `AnimData_Load` in `src/engine/video/sprite.c` stops on the first matching halfword ID. Logged and inferred associations use that first record. Later duplicates remain searchable as stored-only defaults. A package part uses its package base plus the bank stored with its tile index. Package key references use frame indexes independently of frame IDs. Durations are raw fields and can be scaled or clamped by the game.
- **Observed call.** The logger pairs the most recent load request for a resource pointer with a palette request. Its address is a normalized return site. Failed loads, pointer reuse and state restores can make that association stale. The pre-warp marker is excluded from scene counts. The survey deduplicates call tuples, so a count is never a measure of frequency or proof of an on-screen appearance.
- **Inferred link.** A constant pair, symbolic trace or script argument is a possible assignment. Evidence types overlap. A card prioritizes an observed call, then a structural default, then inference. Inspect the full evidence list before deciding whether a change matters in play.
- **Scope.** This workbench covers the sprite pool, large sprite records and sprite packages as decoded by the project. It cannot predict stage backgrounds, final hardware palettes, fades, lighting, scene occlusion, or every dynamic override. Structural defaults can be replaced. Lack of indexed consumers never proves that a bank is unused.

See `docs/ASSETS.md`, `tools/assets/bigpalettes.py` and `tools/mgba/palette_survey.lua` for the input formats.

## Tests

The normal suites use synthetic values. Set `RESOURCEIMPACT_HTML` to include optional checks of the local generated viewer.

```sh
export RESOURCEIMPACT_HTML=build/resourceimpact/index.html
nice -n 18 build/venv/bin/python -B -m unittest discover -s tools/resourceimpact
nice -n 18 node --test tools/resourceimpact/test_viewer.mjs
```

The integration checks recompute every frame histogram, validate record associations and key bounds, and compare the renderer's changed pixels with predicted counts on each assignment's representative frame. Node runs the interaction logic with small element stubs. It does not exercise browser layout.
