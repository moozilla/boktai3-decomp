# ROM data round-trip: sound and code tables (lane data-snd, 2026-12-09)

## Hand-off

Branch `claude/wk-data-snd`. DONE.md section 4, "ROM data without scripts that
round-trips": **79.77% -> 85.03%** on this lane alone; **99.82%** after merging main with the graphics lane (see below).
Sound is done (3,877,352 / 3,877,356 bytes; 4 bytes residue). Code tables went from
6.9% to 86.0% (67,419 / 78,412); 10,993 bytes are residue (below). Graphics were not
touched (another lane).

At integration:

* Run `build/venv/bin/python tools/data_roundtrip.py` once on the merged tree (it
  rewrites `symbols/data_roundtrip.csv` whole; the graphics lane edits the same script,
  in `check_archives`, so expect a textual merge near `main()` only), then regenerate
  PROGRESS.
* `make shifttest` passed here; re-run after merge: the song region and 103 table ranges are now emitted from
  decoded sources (`data/manifest.csv`), and three words that were relocated as pointers
  are now plain bytes (see "Pointer facts").
* Verified on this branch (2026-12-09 ~03:00): `nice -n 19 make -j4` ends `build/boktai3.gba: OK`; `make shifttest` (shift 0x10000: new-game intro, save boot, save menus and field incl. the pause map) all screens `same`. Re-run both after merging with the graphics lane.

**C units own their `.rodata` (started after 03:00).** The route DATA_TRACKING.md 2.3
describes now works: `symbols/c_rodata.csv` lists ranges a C unit defines;
`tools/symbolize.py` marks them in `gen/data.s`, `tools/build.py` drops them, assembles
the data between owned ranges as `.rodata` pieces and links code, then the C units' and
pieces' `.rodata` in ROM order, then the data region (`build/link.ld`). `tools/check.py
UNIT` links the unit's `.rodata` at its address and prints `.rodata: MATCH`; a
deliberate one-byte change prints MISMATCH and exits 1. `build.py` now gives `NAME__addr`
aliases to functions only (file-static data collided). 19 units moved, 593 bytes
(480 were already credited through CSVs, which were removed; 113 bytes new): the three
SceneCharacter model/palette/variant tables, Shop_TickModeMenu's mode order,
Transformation_ComputeResultEquipment's upgrade slots, eleven hit-reaction spark
velocities, Hresvelgr_RefreshTarget's angles, Vanargand_UpdateSweepingProjectileAttack's
half order. Each: `check.py` code and `.rodata` MATCH, no new linter warnings;
`nice -n 19 make -j4` ends `build/boktai3.gba: OK`; `make shifttest` exit 0 (35
screens `same`). Percentage after this: 85.03% (10,227,038 / 12,027,666).

**After merging main (PR 1175), commit 38c71e2d57 and later.** Main's names for the
owned ranges (`*_HitSparkVelocity`, `Shop_ModeMenuModes`, ...) were dropped from
`symbols/data.csv`: the unit's static defines them. Then 36 more units, 56 owned
ranges in all, 849 bytes in `symbols/c_rodata.csv`; tables 86.5% (67,788 / 78,412).
Data without scripts: **99.82%** (12,006,374 / 12,027,666; `tools/romdata.py`, graphics
lane's encoders included). The C-owned ranges now include the 0860xxxx-0861xxxx tables
(`.rodata` no longer has to follow code order), and `choice_menu.c` compares against
`"ALTER"`, `"EXTEND"`, `"VAR"`, `"/ALTER"` string literals, which agbcc lays out byte for
byte. Each commit: `check.py` code and `.rodata` MATCH, linter warnings unchanged,
`make -j4` OK, `make shifttest` exit 0 (35 screens `same`; the shifted ELF shows the
C-owned tables moved by 0x10000).

**Text interpreter (commit e34116cb46).** `struct TextState` is gone: `struct
MessagePlaybackState` (now in `text_state.h`) is the one interpreter state, field 0x11
renamed `spacing` -> `voice` (MOJISE sets it), and `TextWindow` embeds it whole; all 62
units including those headers still match. ProcessTag..MeasureStringLine (13 files,
sharing one `"VAR"`) are merged into `src/ui/dialogue/text_interpreter/text_playback.c`
with its 57 strings as literals (0824DC80..0824DE60). Then 14 more scalar tables
(commit 478644af85). Now 1,549 bytes in C-owned `.rodata`; tables 87.3%
(68,488 / 78,412); data without scripts 99.83% (12,007,074 / 12,027,666).

Left: `gActorSpriteDepthOffsets` (a static const lets agbcc fold the constant
indices), `gSpriteEffectBlinkPeriods` (declared with a second name in a header), tables
declared in shared headers (`gSceneHudMeterFilledTiles`, input-panel animations,
`gSceneCombatActorBouncingParticleFrames`), wireless game items (the unit stops
compiling when its tables become static; not yet looked at), the `__FILE__` strings
(`gSourceFileVon*C`), string-shaped tables declared as byte arrays (weight tags,
play-stats labels: want literals), library rodata (eeprom, libm), and the larger objects.

**Batch after 871d6459a3 (commits 53f7721b6a, the fifty-table commit, 4ff587910a).**
About 65 more scalar tables (one-dimensional and `T x[][N]`, including declaration
lists) moved into their units; 120 units now own 3,074 bytes of `.rodata`. Tables
89.3% (70,013 / 78,412); data without scripts 99.84% (12,008,599 / 12,027,666).
Did not match yet: units whose tables interleave with function-pointer tables still in
asm (homing effect songs, light-fixture palette banks; probably password rows and the
mummy/skeleton/collection-book tables, not checked one by one), headers declaring a
table for several files (`gGolemMirrorFlags`, `gStatusScreenDefaultPhaseTimes`,
`gLightFixtureKeyframes`, ...), Nidhoggr part delays and flash alphas, play-stats
widget positions (47 bytes, an odd size).

Next step: `python3 cands.py 32`-style list (scalar arrays with one using unit), then
the struct-typed tables, then strings as literals.

## What round-trips now, by kind (bytes moved to matched)

| Kind | Bytes | How | In the build |
|---|---:|---|---|
| Song headers and 5,525 track streams | 545,736 | `tools/datafmt/m4a_songs.py`: MPlayDef-style text, `build/sound/songs.s` | yes (manifest `m4a_songs`) |
| Voices outside walked voicegroups (6,739 voices in all, 80 of them a voicegroup that sat in the tables unit) | 15,732 | `data_roundtrip.py` voicegroup codec over `082502B4-08263E98` | no (as the other samples/voicegroups) |
| Unreferenced PCM samples (2) | ~7,650 | header chain between walked samples | no |
| Keysplit tables (9) | 852 | JSON key-to-voice lists | no |
| Sample `.align 2` padding | ~700 | each sample re-encodes with its zero padding | no |
| Programmable waves (16 more) | 256 | wave codec over all 32 | no |
| Music player table (`082643EC`, 32 players) | 384 | JSON `{info, tracks, num_tracks, unknown, usage}` | no |
| Callback tables (78 runs of adjacent tables) | 8,616 | `callback_array` CSVs in `data/code_callbacks/` | yes |
| TilemapPanel_Initialize's two layouts | 41,312 | screen pages and `TerrainColumn` cells as JSON grids, 0x188 + 0x117 tiles as PNG | no |
| Monster book `PaletteDisplayEntry` [104] | 3,744 | JSON rows | no |
| Pause map areas | 3,344 | `tools/datafmt/map_menu.py`, `data/map_menu/*.csv` | yes |
| MP2K library tables (pret `m4a_tables.c`) | 728 | `tools/datafmt/m4a_tables.py`, JSON | yes |
| Typed struct/scalar arrays (23 tables) | 3,264 | `tools/datafmt/struct_table.py`, `data/tables/*.csv` | yes |

`tools/datafmt/check.py` passes for every manifest entry; `tools/symbolize.py` emits
`gen/data.s` from them with no label inside an item and every accepted pointer encoded
as a pointer (data pointers 33,750 -> 33,747: the three false ones below).

## Pointer facts

`symbols/nonpointer_ranges.txt` gains:

* `08E3716C`: GCL bytecode whose bytes read as `085F0612`, the middle of song 799's
  track pointer. It put a label inside a song header.
* `08610E98-08611BA8`: the pause map tables are bytes; `08610EA8` and `08611AD4`
  were relocated as `_082000E6+0x1a` and `_081100FA+0x7`. Had code moved, those map
  bytes would have changed.

## Residue (one attempt each; not round-tripping)

* Sound, 4 bytes: the zero word at `082673C4` right after the 1,483-entry song table.
  Not a sample header, not an alignment; maybe a terminator. Unexplained.
* Code tables, 10,993 bytes in about 490 objects (median about 12 bytes):
  * about 9.5 KB is the C files' small `.rodata`: local array initializers, struct
    constants and `Vec`-like triples read by about 460 labels in C. Typing each one as a
    one-off CSV would be 400+ manifest rows; the right form is the C itself (2.3).
    Largest: `0824E318` (908, `axe.c`, declared `u8[]`, layout unknown),
    `0824DF98` (320, `RoamingStateTable`), `0824DBC0` (184, `ResultTutorialStep`),
    `0824E15C` (176, `ghoul.c`, `u8[]`).
  * 1,496 bytes of library `.rodata` (libm fdlibm constants, librfu, EEPROM): the
    label runs mix several fdlibm `static const` objects and a string per run, so the
    extents need the library source. Not attempted beyond identifying them.
  * a 40-byte `__FILE__` string after SceneCharacter's variant table (`0824FBF8`), left
    as residue on purpose: it is a developer path.

## Verification

* `tools/datafmt/check.py`: all entries OK.
* `build/venv/bin/python tools/data_roundtrip.py`: 216 ranges, no failures.
* `python3 tools/romdata.py` / `tools/progress.py`: numbers above.
* Unit tests: `tests.tools.test_actor_command_tables`, `test_sound_test_lists`,
  `test_player_animations`, `test_actor_marker_studio`, `test_callback_array`,
  `test_math_lookup`, `test_progress`: 45 OK.
* `nice -n 19 make -j4`: `build/boktai3.gba: OK`.
* `nice -n 19 make shifttest`: every screenshot `same` in all three scripts.
