# Data round-trip: graphics (2026-12-09, lane data-gfx)

## Hand-off

Done: every graphics byte of the ROM data region now round-trips. Two kinds were
missing; both got an encoder in `tools/data_roundtrip.py` and both re-encode
byte-exact (no residue). Branch `claude/wk-data-gfx`. Next step for a successor:
nothing left in graphics; the remaining data gap is sound (569,453 bytes) and code
tables (73,865 bytes), owned by other lanes, plus 10,664 bytes of Other/unknown.

## Kinds that did not round-trip (before)

From `symbols/rom_data.csv` units of kind `graphics` minus `symbols/data_roundtrip.csv`:

| Kind | Range | Bytes | Layout |
|---|---|---:|---|
| Large sprites (`98F5`, one archive entry) | `08A2D960-08BDDE08` | 1,770,664 | uncompressed: header, 381 sprite records, 4bpp tiles, 3,249 frames, 6,561 OBJ parts, 4 zero bytes |
| Animation scripts (`922E`, `anm`, 75 entries) | `08614FA4-08617084` | 8,416 | uncompressed: sequence records and u16 keys |

No compressed graphics were outstanding (all LZ77 map blocks already recompress
byte-exact).

## Encoders

* `large_sprites`: JSON (per sprite: name hash, size, center, frames with palette
  and parts {shape, size, flags, x, y}) plus one indexed PNG per sprite (a row per
  frame, the parts side by side). All offsets, counts and tile counts are derived
  on re-encode: records, frames, parts and tiles are contiguous and in order
  (checked over all 3,249 frames).
* `animation_script`: JSON per sequence (the two record bytes as flags/group/count,
  keys as frame `>> 6` and six-bit duration); offsets, key total and the
  terminating padding are derived.

Both are registered in `check_archives` beside the other entry codecs, which is how
existing graphics round-trip (the build still emits archive entries as extracted
`.bin` files through `datafmt/resource_archive`, as it does for the CB05 packages,
tilesets, font and palettes already counted).

## Verification

`build/venv/bin/python tools/data_roundtrip.py` reports both kinds exact and lists
no failures; `symbols/data_roundtrip.csv` regenerated (it also picked up two code
tables, `bouncing_object_callbacks` and `lun_route_progress_rates`, 44 bytes, whose
manifest sources exist in this worktree). No ROM build: tools and metadata only.

## Numbers

| | Before | After |
|---|---:|---:|
| Graphics matched | 5,317,300 / 7,096,380 (74.9%) | 7,096,380 / 7,096,380 (100.0%) |
| Data without scripts (PROGRESS.md) | 79.77% | 94.56% (11,373,684 / 12,027,666) |
| ROM data incl. scripts | 74.83% | 88.70% |

Bytes moved to round-trip: 1,779,080 graphics (+44 code-table bytes).

## Residue

None for graphics.
