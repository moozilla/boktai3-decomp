# Tracking ROM data like code

Tags: #data #progress #process

How decomp.dev and objdiff measure data, what this project has for the ROM's
non-code bytes, how much of them is identified today, and a plan to report ROM
data progress and show data diffs. Research of 2026-10-27; numbers below are from
`main` at `e8f4b9d4d`. The current figures are always in [PROGRESS.md](../PROGRESS.md)
(`python3 tools/progress.py`).

ROM data here means everything in the cartridge that is not code: tables,
graphics, maps, fonts, text, scripts and sound. It is a different thing from the
**RAM** inventory (`symbols/ram.csv`, [RAM.md](RAM.md)), which decomp.dev's
"data" measures counted until 2026-10-27. Since then the report's data measures
are ROM data only (section 4), and RAM is tracked in PROGRESS.md alone.

## 1. How objdiff and decomp.dev measure data

Sources: objdiff `objdiff-core/protos/report.proto` and
`objdiff-cli/src/cmd/report.rs` (main at `9aeec9cb`, 2026-10-19), and
`objdiff-core/src/diff/data.rs`; the project page on decomp.dev.

**The report.** `Measures` has three data fields next to the code ones:
`total_data`, `matched_data` (+ `_percent`) and `complete_data` (+ `_percent`).
They exist at three levels: the whole report, each `ReportCategory`, and each
`ReportUnit`. A unit also has `sections`: one `ReportItem` per section (name,
size, `fuzzy_match_percent`, virtual address). Functions are listed per unit;
data symbols are not listed in the report at all.

**How `objdiff-cli report generate` fills them.** For each unit it reads the
target object (built from the original) and the base object (built from source)
and diffs them. Then for every section:

* a section of kind **Data** (`.data`, `.rodata`, `.sdata` and similar) or **Bss**
  adds its whole size to `total_data`, and adds it to `matched_data` only when
  the section matches **100%**. A section that is 99% right counts zero matched
  bytes; there is no per-symbol data credit.
* a **Text** section is counted function by function (`total_code`,
  `matched_code`, fuzzy percent weighted by size).
* `complete_data = total_data` when the unit is marked complete (linked), else 0.

So in objdiff's terms "data" is `.data` + `.rodata` + `.bss`: initialized ROM
constants and RAM alike. A data section's match percent is a byte diff of the
section (up to its last symbol's end) plus a relocation check: a pointer word
matches when it points at the same symbol name and addend, so moved data still
matches.

**What it needs from a project.** Objects with real sections: data in a section
named `.rodata`/`.data` (data in `.text` is diffed as code), symbols with sizes
(`.size`, `.type @object`) so the GUI can show one diff per table, and
relocations for pointers. In the objdiff GUI the data diff is a hex view per data
symbol with differing bytes and relocations highlighted.

**decomp.dev** reads the objdiff v2 JSON (`jp_report` artifact,
[PROGRESS_CI.md](PROGRESS_CI.md)). The project page offers **Code** and **Data**
as two measures (it shows "Code (2.41 MB)" and "Data (25.65 kB)" as the choices)
and the category filter. Selecting Data shows `matched_data` over `total_data` for
the selection. It takes the numbers as given; it never sees objects. Our report is
written by `tools/progress.py`, not by objdiff-cli, so we decide what the data
fields mean, as long as the meaning is stated and stable.

## 2. What we have

### How the build emits ROM data

All ROM data comes from one generated file, `gen/data.s` (`tools/symbolize.py`),
assembled into one object (`build/asm/data_g.o`, section `.text`) and linked
after the code. No C file defines ROM data: no `src/*.c` has a `const` table, and
the link script takes only `.text` from each object. C reaches data through
`extern const u8 gUnk_XXXXXXXX[];` labels (807 distinct ROM data labels are
referenced from C today; `tools/build.py` refuses raw ROM addresses).

`gen/data.s` covers `0824DAFC–09000000` (14,361,860 bytes, 1.54 MB of it the zero
padding after `08E88144`). Its lines are of three kinds:

| What | Bytes | Share of the data region |
|---|---:|---:|
| `.incbin "baserom.gba"` slices | 4,620,274 + padding | 36.0% |
| `.4byte SYMBOL`: ROM pointers written as symbols (32,479 words outside the manifest ranges) | 129,916 | 1.0% |
| emitted from `data/manifest.csv` sources (below) | 8,071,898 | 63.0% |

and **20,189 labels**, of which **5** have names (`gSongTable`, `gScriptTextPtrs`,
`gScriptText`, `gEventBytecode`, `gEventBytecodePtrs`); the rest are
`gUnk_ADDR`, created where code or a pointer references the address. Labels have
no size, so a label is a start, not an object.

**Decoded ranges** (`data/manifest.csv`, [DATA.md](DATA.md)): a format module in
`tools/datafmt/` decodes a range to a source file and encodes it back
byte-exact; `symbolize.py` emits the range from that file instead of
`.incbin` slices.

| Format | Ranges | Bytes | Source | Kind |
|---|---|---:|---|---|
| `keyed_callbacks` | the script command table `08603300–08604998` | 5,784 | `data/actor_registry.csv` (committed) | decoded |
| `text_bank` | `08D6B1E4–08DD6B96` | 440,754 | `build/text/bank.tsv` (extracted) | decoded |
| `resource_archive` | 10 archives `08614DCC–08D5A85C` | 7,625,360 | `build/res/LABEL/index.txt` + one `HASH.bin` per entry (extracted) | split |

"Decoded" means the source is an editable form (CSV rows with named callbacks,
text strings). "Split" means the container (count, hash table, offsets) is
regenerated and each entry is its own file, but the entries are opaque bytes
copied out of the ROM: an LZ77 map is still LZ77, a palette is still raw words.
Each format module now declares which (`SOURCE = "decoded"` or `"split"`).

**`symbols/data.csv`** names 13 ROM objects (10 in the data region), five with a
size. It is a hand list from early mapping, not an inventory.

The ROM regions not covered by a manifest range:

| Range | Bytes | Contents ([ROM_MAP.md](ROM_MAP.md)) |
|---|---:|---|
| `0824DAFC–08603300` | 3,889,156 | 11 KB constant tables (see 2.3), then MP2K sound: voicegroups, song table, 415 PCM samples, 5,525 track streams |
| `08604998–08614DCC` | 66,612 | pointer tables, Thumb callback tables (actor/state dispatch) |
| `08D5A85C–08D6B1E4` | 67,976 | save signature and `Script_ReadProcTable` directory including sentinel |
| `08DD6B96–08E5FA6C` | 560,854 | text alignment, empty section header, two lengths, GCL procedures and main |
| `08E5FA6C–08E615F0` | 7,044 | equipment, consumables and item action definitions |
| `08E615F0–08E8791C` | 156,460 | cutscene director messages, step and scene lists and index |
| `08E8791C–08E88144` | 2,088 | engine commands and other C tables |

### What the Studio knows

The Studio (`tools/studio/serve.py`, ROM view `/rom`, built by
`tools/studio/atlas.py rom_tree()`) splits the whole ROM into blocks in address
order (functions by subsystem, each archive by resource, sound by song, sample and
voicegroup, the tileset library by tileset, the large sprites by sprite) and gives
each block an understanding level:

* **named**: decoded and given a meaning (a labeled map, palette, sprite, song title, tileset);
* **decoded**: the format is understood and a tool renders or plays it
  (sprites, maps, tiles, palettes, fonts, animations, text, scripts, sound);
* **located**: the extent is known but not the format;
* **unmapped**: bytes no tool or document accounts for;
* **free**: the zero padding.

Over the data region (`0824DAFC–08E88144`, 12,822,088 bytes; computed with
`rom_tree()` on 2026-10-27, which takes about 17 minutes from a cold cache):

| Level | Bytes | Share | Largest parts |
|---|---:|---:|---|
| named | 3,651,846 | 28.5% | large sprites 1.73 MB, tilesets 1.59 MB, sprite packages 0.32 MB |
| decoded | 8,664,899 | 67.6% | sound 3.85 MB, maps 1.75 MB, sprite packages 1.21 MB, event bytecode 0.72 MB, text 0.44 MB, tilesets 0.23 MB, font 0.20 MB, palettes 0.10 MB |
| located | 500,931 | 3.9% | `HP` terrain 0.38 MB, pointer tables `0860xxxx` 76 KB, the tables after code 11 KB, sound tables 22 KB, the `CEAA` blob 11 KB |
| unmapped | 3,184 | 0.0% | one gap at `087C4C98` |

(1,228 bytes fall in gaps below the view's block threshold.) So the Studio already
accounts for about 96% of the data bytes with a known format, but its levels are
coarse: a region is "decoded" when its kind has a viewer (the event bytecode and
the `Script_ReadProcTable` tables count because their kind is "script"), and `HP`
terrain shows as "located" although `tools/assets/hp.py` decodes all 528 entries
(`ARCHIVE_KINDS` maps it to "collision", which is not in `DECODED`). It is a
view of understanding, not of what the build emits from source.

Decoders the Studio and `tools/assets/` have beyond the build's formats: sprite
packages, large sprites, `MP` maps (LZ77), `ptn` tilesets, `HP` terrain, palettes
and the sprite palette pool, fonts, animations, MP2K sound (`tools/m4a.py`,
`tools/studio/sound.py`), GCL scripts (`gcl/`). None of them is a build format:
they read the ROM, they don't emit it.

### 2.3 A finding: the C files' `.rodata` is still there

The 11 KB "misc constant tables after code" at `0824DAFC–08250674` are the
**`.rodata` of the game's C files**, in link order: the 293 function pointers in
it point at code in ascending order (`0801D208` from `0824DBD4`, `08063A20` from
`0824DF90`, `08182F0C` from `0824EF18`, … `082313CC` from `0825029C`), with only 7
backward steps, each inside one table. The linker put every object's `.rodata`
after all `.text`, object by object, the standard GNU ld layout. So the tables C
code reads (callback tables like the result tutorial's at `0824DBC0`, the speaker
names `TextState_ProcessTag` compares, small constant arrays) can move into the C
units that use them, as `const` arrays in C, and be checked like code. This is
exactly what objdiff calls a unit's `.rodata`.

**How a unit owns its `.rodata` (2026-12-09).** List the range in
`symbols/c_rodata.csv` (`start,end,unit`) and define the data in the unit as ordinary C
(a `const` array, or a local initializer such as `s32 t[40] = {...}`, which agbcc
places in `.rodata`). `tools/symbolize.py` wraps the range in `@ c_rodata` markers in
`gen/data.s` (the pure-asm `asm/rom.s` build keeps the bytes); `tools/build.py` drops
the block, assembles the data between owned ranges as small `.rodata` objects and
links code, then every listed unit's and piece's `.rodata` in ROM order, then the data
region. `tools/check.py UNIT` links the unit's `.rodata` at the listed address and
prints a second verdict (`.rodata: MATCH`; up to three bytes of zero tail padding in
the range are accepted). A unit's owned ranges must be contiguous per section.

**The tables from `08603300` on are the C files' `.data`.** After the `.rodata` of every
object, the libraries (libm) and the sound data comes a second run of tables that again
follows code order object by object (the actor registry at `08603300`, then
`gPaletteModeCallbacks` of `palette_controller.c`, ...). These are the objects'
initialized non-const data, which the original link left in ROM and the game reads in
place. Three facts agree: no table there is a local initializer's template (those are
`.rodata`); headers the decompilation wrote early declare them without `const`
(`gLightFixtureKeyframes`, `gActorControllerActionCallbacks`); and a `static const` copy
lets agbcc fold constant-index reads that the original code performs
(`gActorSpriteDepthOffsets`), which it cannot do for non-const data. So a unit's range from
`build.DATA_SECTION_START` (`08603300`) on is its `.data`: define the table without the
top-level `const` (`static void (*sHandlers[])(...)`, `static u16 sTimes[]`), and
`build.py` / `check.py` link the unit's `.data` there (`.data: MATCH`). A unit can own
one `.rodata` range and one `.data` range. Each `.rodata` input starts at
its ROM address's alignment. The shift test's gap is a `.rodata` object at the start
of the data region, so C-owned ranges shift with the rest. String literals work:
agbcc emits a function's literals in order of use, each 4-aligned. A literal two units
share in the ROM (one copy) means they were one source file: merge them first
(`tools/merge_unit.py`). `build.py` aliases `NAME__addr` to functions only, so file-static data in two units does not collide. Other units' `.rodata` (the library units
that emit a literal there today) is still not linked. `tools/data_roundtrip.py` credits
the listed ranges (tool `c`).

A `.rodata` table whose definition changes the code it is read by was defined after its
readers. agbcc folds a constant-index read of a const table, and reuses loaded words of a
const object across calls, only once it has seen the definition; defined below the last
reader (the declaration above stays `extern`), the code is unchanged, and the ROM order
of the `.rodata` agrees (`large_scene_animation_controller.c`). A reader that needs
the object non-const to match (struct copies of collider shapes in
`Nidhoggr_InitParts`, `effect_pool.c`) keeps a non-const `extern`; agbcc only warns
that the const definition follows it, and the conforming `const` declaration goes under
`#ifdef UBFIX` for the port. A data-only unit (no functions, `src/lib/m4a/m4a_tables.c`)
is allowed when `c_rodata.csv` lists it.

## 3. Historical measurements and tracking rules

Current measurements live in [PROGRESS.md](../PROGRESS.md). Run
`python3 tools/romdata.py` for a ROM-free breakdown. The 2026-10-28 snapshot
below predates the separation of GCL from the cutscene director and the other
tables after main.

| ROM data region `0824DAFC–08E88144` | Bytes | Matched (round-trips) | Identified |
|---|---:|---:|---:|
| **all** (decomp.dev headline) | 12,822,088 | **74.79%** (9,589,097) | 99.1% |
| Graphics | 7,096,380 | 74.9% | 100.0% |
| Palettes | 135,524 | 100.0% | 100.0% |
| Sound | 3,876,396 | 85.3% | 99.4% |
| Text | 440,754 | 100.0% | 100.0% |
| Actors | 5,784 | 100.0% | 100.0% |
| Tables (code rodata) | 79,372 | 0.0% | 0.0% |
| Scripts (GCL) | 794,422 | 0.0% | 100.0% |
| Other/unknown | 393,456 | 97.3% | 97.3% |

All 1,680,000 bytes of LZ77 blocks (252 maps, 528 terrain entries) round-trip by
content, and the greedy compressor of `tools/lz77.py` (longest match, nearest
first, minimum displacement 2) reproduces every stored stream byte for byte, so
the game's own compressor was that algorithm.

How the build emits the region is a separate question: decoded source 3.5%,
extracted resource files 59.5%, `.incbin` 37.0%. The build does not have to use
the editable form for a byte to count.

## 4. The report (revised 2026-10-28)

The owner's rules: the headline data measure is ROM data; RAM leaves the
decomp.dev report and is tracked in PROGRESS.md; one data-only category per kind;
"matched" means the content round-trips through a project tool, verified.

### Matched: content round-trip, verified

A byte is **matched** when a project tool (tools/assets, tools/studio,
`tools/m4a.py`, datafmt, gcl) does both:

1. decodes it to an editable, meaningful form: PNG plus JSON metadata for pixels,
   JSON or `.pal` for palettes, WAV plus JSON for samples, JSON with named fields
   for structures, CSV with named fields for tables, text for the text bank;
2. re-encodes that form to the same bytes.

The build does not have to consume that form. A viewer is not enough: the form
must re-encode, so an edit loses nothing. Fields whose meaning is unknown stay as
raw named numbers in the JSON (`unknown`, `h0`), as in `data/` (DATA.md); a block
with bytes outside every known section (a nonzero gap) does not count. For LZ77
blocks the decompressed content must round-trip; whether recompression is
byte-exact is a separate number in PROGRESS.md (level `lz-exact` against
`lz-content`), not a requirement.

**Identified** (a decoder exists, no encoder) is a PROGRESS.md number, not a match.

### Verifying without the ROM in CI

`tools/data_roundtrip.py` (run locally with `build/venv/bin/python`, it needs the
ROM, numpy and Pillow) runs each codec on every block it supports: decode, write
the editable form (an in-memory PNG through Pillow, WAV through `wave`, JSON or CSV
text), read it back, encode, compare. Blocks that come back byte-exact go to
`symbols/data_roundtrip.csv` (`start,end,what,tool,level`): ranges and codec names
only, no ROM bytes and no content hashes. `tools/romdata.py` and
`tools/progress.py` read that manifest in CI. Re-run the checker after adding or
changing a codec, then regenerate PROGRESS.

| Codec (`tool`) | Blocks | Editable form |
|---|---|---|
| `datafmt/text_bank` | the text bank | `bank.tsv` (strings via `data/charmap.tsv`, blobs) |
| `datafmt/keyed_callbacks` | the script command table | `data/actor_registry.csv` (key, callback name) |
| `datafmt/resource_archive` | the 10 archive containers | JSON entry list (name hash, offset) |
| `palette` | 195 `92B3` palettes, the `9B1B` pool | JSON: colors as `[r, g, b]` (+ the bit-15 flag), header words |
| `font` | the `A635` font | PNG sheets of the 128 8×16 and 1,537 16×16 glyphs + JSON header |
| `tileset` | the `CEEF` library | JSON tileset table and index lists + PNG of the 49,638-tile pool |
| `map` | 287 `MP` maps (252 LZ77) | JSON layers (unblocked grids), metatiles (tile, flips, bank) + PNG own tiles |
| `terrain` | 528 `HP` entries (LZ77) | JSON grid cells, boxes, paths, nav meshes |
| `sprite` | 46 `CB05` packages | JSON frames, animations, parts, keys + PNG tile sheet |
| `m4a` | 417 PCM samples (2 no voice uses) with their `.align 2` padding, 32 wave samples, all 6,659 voices (every voicegroup), 9 keysplit tables, the 32-entry player table, the song table | WAV + JSON header; JSON voices (pret field names); JSON key-to-voice lists; JSON players; CSV song table |
| `tables` | `TilemapPanel_Initialize`'s two layouts (screen pages, `TerrainColumn` cells, tiles), the 104 monster book display entries | JSON grids with named bit fields; PNG tiles; JSON `PaletteDisplayEntry` rows |
| `datafmt/m4a_songs` | song headers and the 5,525 track streams | MPlayDef-style text (`build/sound/songs.s`), emitted by the build (2026-12-09) |

### Categories and units

`symbols/rom_data.csv` (`start,end,kind,unit,identified,evidence`) tiles the data
region with 20 units of one kind each (`romdata.py` checks the tiling). The report
(`progress.py --json`, `add_rom_data`):

* headline `total_data`/`matched_data`/`complete_data`: ROM data only (scripts included);
* one data-only category per kind: `rom_graphics`, `rom_palettes`, `rom_sound`,
  `rom_text`, `rom_actors`, `rom_tables`, `rom_scripts`, `rom_other`, named
  `ROM data: Graphics` and so on; their totals sum to the headline;
* one unit per inventory row, `ROM data: KIND/UNIT`, in exactly one category, with
  data measures only and one `.rodata` section item; code units carry no data, and
  the headline unit counts stay those of the code.

**Actors** is its own category: the actor registry (`08603300–08604998`, 722
key-to-constructor records) is the game's object type table. **Tables** is the
code's constant data: the C files' `.rodata` (2.3) and the pointer and dispatch
tables. They count as typed C `const` arrays in the units that use them, or as a
CSV with named, typed fields that round-trips.

### GCL source and matching

GCL has its own decomp.dev category within ROM data and its own section
beside C in PROGRESS.md. Its sole source of matching credit is
[`gcl/progress.csv`](../gcl/progress.csv). Reproduce it with
`build/venv/bin/python -m tools.gclsubset check`. Use `check --record` after
reviewing name or compiler changes. The CSV contains procedure IDs, extents,
status and blocker counts. Source and game text stay private in `build/`.

The [compiler](../tools/gclsubset/README.md) verifies the U33J digest, recovers
packet trees, prints editable source, parses it again, and reassembles each
declaration. It checks the freshly linked directory including its sentinel,
the body and main with both lengths against the original. Call IDs are one
greater than slots. ID 1 owns the leading body at offset zero. The remaining
zero slots alias that offset and add no code. Main is its own declaration.

A procedure is **matched** when it recompiles byte-exact and has evidenced
names for itself, its referenced procedures, native actor and command keys,
and variables including frame slots. Unverified callbacks, unknown dynamic
selectors and position-only argument labels remain blockers. Arg0 is the
VM's result register. Numeric literals, instance IDs and text bank indices
are operands with known types. Unknown opcodes fail the entire audit.
The compiler reports round-tripping code with unresolved names as
**decompiled**. The linker generates the directory, size words, save
signature and text alignment from [the GCX layout](../notes/gcx-layout_2026-12-12.md).
It counts those fields as **linked**. The remaining four-byte header of the
empty section stays **unknown**. Only matched bytes
earn credit. The completion checks use exact integers so rounding cannot hide
a missed extent.

The text codec owns the GCX offsets and text. `Script_LoadScript` uses the
first and fourth offsets for code and section three. It reads a signature
that `Save_ReadMainState` compares with the saved game. Changing that word
could invalidate saves. None of the equipment, item or director data after
main contributes to GCL coverage.

### Gaps recorded in the October snapshot

| Bytes | Kind | Block | Decoder today | Missing |
|---:|---|---|---|---|
| 1,770,664 | Graphics | `98F5` large sprites (381) | `tools/assets/bigsprites.py`, the Studio | a codec: frame/part tables to JSON, pixels to PNG |
| 794,422 | Scripts | GCL bytecode and procedure tables | `tools/assets/gcx.py`, `gclview.py` | a GCL compiler from `gcl/src/`, then names |
| 545,736 | Sound | song headers and 5,525 track streams | `tools/m4a.py` walk, Studio player | an m4a `.s` disassembler and assembler (pret macros) |
| 79,372 | Tables | code `.rodata`, pointer and dispatch tables | none (located) | typed C arrays (2.3) or typed CSV |
| 23,717 | Sound | keysplit tables, the player table, voicegroup gaps | partly (`sound.py`) | JSON for keysplits and the player table |
| 10,664 | Other | the `CEAA` blob | none | a format |
| 8,416 | Graphics | `922E` animation scripts (75) | partly (portrait animation in `atlas.py`) | a decoder and codec |

### Next steps from that snapshot

1. Large sprites (1.77 MB): the biggest single gain.
2. The GCL compiler now works. Names and unresolved storage remain.
3. m4a song `.s` round-trip.
4. Code `.rodata` into C: move the tables after the code into the C units that
   read them as typed `const` arrays. The link must place each object's
   `.rodata` in ROM order after all `.text`.
5. objdiff data diffs: once data lives in `.rodata` sections with sized symbols,
   an `objdiff.json` can pair a target object per data unit with one built from
   source. Until then `tools/datafmt/check.py` and `tools/data_roundtrip.py` are
   the byte-exact checks.

## Studio fix (2026-10-27)

`atlas.py speaker_portraits()` looked for `thumb_func_start sub_0803232C` in
`gen/code.s`; the function has been renamed (`TextState_ProcessTag`), so the
Studio index (and with it the ROM view) failed to build. It now takes the current
name from `symbols/functions.csv`.

## Recovered records and remaining gaps, 2026-12-12

The current source of verified ranges is `symbols/data_roundtrip.csv`.
`tools/romdata.py` unions overlaps before measuring a category. When a
small gap would round to 100%, the report adds decimal places and gives
the remaining byte count. Exact reconstruction of a container still
leaves work on its contents. Binary entries in the text bank and unnamed
fields inside known records are examples.

* [Common OBJ sheets and forging tables](ASSETS.md#common-obj-frames)
  have standalone import and export via `tools/romsource.py`.
* MP2K song ID 0 and 460 other table entries point at 082673C4.
  This is the four-byte prefix of a zero-track SongHeader. MPlayStart
  also reads its tone pointer at +4, which is zero and already covered
  by the first PCM sample header. The manifest gives only the prefix to
  the zero-track song.
* `tools/assets/object_data.py` parses the original compiler filenames
  and their word alignment privately. It also resolves the orbit
  callbacks, EEPROM and RTC pointers and RTC version, decodes the
  fdlibm enum, and constructs the newlib reentrancy state and locale.
  Linking the local agbcc `libc/reent/impure.o` with .rodata at 086032CC
  and .data at 08E87E54 reproduces both sections. Zero fill between the
  two-byte locale and the first .data object at 08603300 is checked
  separately from the locale characters.
* `tools/romsource.py extract build/runtime runtime` decodes the command,
  solar, palette and link tables after the director. Rebuild with
  `tools/romsource.py build build/runtime -o build/runtime.gba` under
  the project Python interpreter. The solar bounds are read by
  Solar_ApplyIntensityModifiers. Solar_GetLevelForIntensity has independent
  comparisons in code. Editing only the data will leave those in place.
  ChoiceMenu_GetHighlightColor adds the first tick field twice and never
  uses the final increment in a comparison.
* The palette lookup has **183** pairs. ResourceLookup_FindValue tests the
  final key even when the search converges to index 182. Linked-player
  movement modes 32 and 33 index the first two half-charge handlers
  from the full-charge base. Modes 31–33 from the half-charge base index
  the first three phase handlers, including a null. `movement_handler`
  reports the physical entry. A changed callback there affects both
  views. `tests/tools/test_runtime_tables.py` verifies every lookup,
  neighboring keys, the highlight cycle and solar limits under mGBA.

The [actor registry timestamp](../notes/registry-date_2026-12-12.md)
at 08604998 is identified by comparing nine builds across the trilogy.
The date of the script image, which controls save compatibility, is
stored separately.

The [constant at 0824E1A4](../notes/ghost-random-pool_2026-12-12.md) is
compiler output. Both routes through `Ghost_AdvanceApproachRoute` now
draw from the shared random table. An intermediate expression survives in
the compiler's constant pool after the last instruction using it has gone
away. The object contains a four-byte addend of `0203B000` and a relocation
to `gHeapHead` at `02000714`. The linker writes their sum, `0403B714`,
at the original location. The build drops the corresponding four bytes
from the assembly input and compares the linked result with the cartridge.
The attribution of a neighboring filename in
[rodata6](../notes/rodata6_2026-12-09.md) remains tentative.
