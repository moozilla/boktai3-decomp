# ROM map — Boktai 3 (U33J)

The 16 MiB ROM uses bytes through `0x08E88143`, leaving **1.47 MiB of zero
padding** (`0x08E88144`–`0x08FFFFFF`) — free space for the translation, and the
ROM can also grow to 32 MiB.

Confidence: **high** = verified by rebuild, emulator, or rendering;
**medium** = consistent evidence (coverage/reader functions) but not decoded.

| Range | Size | Contents | Conf. | Evidence |
|---|---|---|---|---|
| `08000000–080000BF` | 192 B | GBA header (`BOKTAI3`, `U33J`, maker `A4`) | high | spec |
| `080000C0–0800034F` | | crt0 (ARM): stacks, `IntrMain` install, `AgbMain` call; `IntrMain` at `080001F0` is copied to IWRAM `03003A60` | high | disasm |
| `08000350–0800145B` | 4.3 KB | ARM **C** (agbcc, APCS frames) linked at **IWRAM `03000000`**: six functions, the first `Palette_CacheObjectBankArm` (`src/engine/iwram_code.c`) | high | IWRAM dump matches ROM; matched C |
| `0800145C–0824DAF9` | 2.3 MB | **Thumb code** (agbcc), 7,868 functions; includes Nintendo `libagbsyscall` at `08248590` | high | bit-identical reassembly |
| `0822F248–0822F647` | 1 KB | MP2K `SoundMainRAM` (mixer), linked at **IWRAM `030035F0`** | high | IWRAM dump; 0x630 stereo-buffer offset |
| `0824DAFC–08250673` | 11 KB | misc constant tables after code | medium | |
| `08250674–082638FF` | 77 KB | MP2K **voicegroups** (81) | high | `tools/m4a.py` |
| `0826456C–08267423` | 11.6 KB | MP2K **song table** — 1,483 entries `{song*, u16 ms, u16 me}`, entry 0 = 0-track dummy | high | walk + shift test |
| `082641EC–0857D8D7` | 3.2 MB | MP2K **PCM samples** (415 wave headers + 8-bit signed data) | high | walk; mixer coverage |
| `0857D8D8–08602C8B` | 0.5 MB | MP2K **track streams** (5,525) and song headers; 5,611 unaligned GOTO/PATT/REPT pointers | high | walk + shift test |
| `0860xxxx–0861xxxx` | | pointer tables incl. Thumb function-pointer tables (`086056EC`, `086121C8`, `0861256C`, `08613E18`) — likely actor/state dispatch | medium | scan, readers `0822580C` |
| `0865xxxx–0875xxxx` | | **BG graphics**: inside the `map` archive (`08617084–087C4C98`): 43 maps carry their own tiles (menus, screens, the HUD), the rest use `ptn` tilesets; loaded by `BgGfx_LoadTiles` / `BgGfx_LoadTilemap`, LZ77 via `LZ77UnCompWram` (`tools/assets/tilesets.py`) | high | archive walk, rendered |
| `0870A230–0870C217` | 8 KB | pause-menu / HUD BG tiles: the own tiles of map `A597` (raw, entry at `0870A14C`) | high | VRAM→ROM map, 2007 notes, rendered |
| `0870C238–…` | | pause-menu tilemaps, one per screen every `0x200` (items `0870D578`, status `0870DD78`, config `0870DF78`) | high | coverage per screen |
| `0882xxxx–088Bxxxx` | | data copied with CpuSet/CpuFastSet; read by `sub_08215D40` | medium | coverage |
| `089F8F00–089FAEFF` | 8 KB | **8×16 font**, chars `0x20–0x9F` (+ accented Latin at the top) | high | rendered |
| `089FAF00–08A2AEFF` | 192 KB | **16×16 kana/kanji font**, glyph = code − `0x8000` | high | rendered |
| `08A2xxxx–08B1xxxx` | | graphics (portraits e.g. `08B154B4`): the pixel data of the `98F5` large sprites (archive `08A2D944–08BDDE08`) | high | archive walk, rendered |
| `08BE2F04–08CDxxxx` | | **sprite (OBJ) graphics**: the tile sheets of the `CB05` sprite packages (archive `08BDDE08–08D530DC`): button labels (`08BE2F04`, package `1289`), menu titles (`08C11880`, `08C15880`), bike/course menus | high | archive walk, `ObjGfx_LoadTiles`, rendered |
| `08D530DC–08D5A85B` | 30 KB | sprite palettes | high | palette codec |
| `08D5A85C–08D6B1E3` | 67,976 B | signature, 16,992 procedure slots and sentinel | high | Script_LoadScript and GCL linker |
| `08D6B1E4–08D6B1F7` | 20 B | section offsets and text header | high | text_bank codec |
| `08D6B1F8–08D74DDB` | 39 KB | **script text pointer table**: 9,977 × u32, bit 31 = text, offset from `08D74DDC` | high | dump round-trips |
| `08D74DDC–08DD6B95` | 400 KB | **script text bank** (ASCII + 2-byte codes `0x80xx–0x85xx`, inline `<TAG=…>` markup) | high | dump round-trips |
| `08DD6B96–08DD6B97` | 2 B | GCX string alignment, prefix of FON | high | [GCL linker](../tools/gclsubset/README.md) |
| `08DD6B98–08DD6B9B` | 4 B | empty fourth section's header word, skipped by Script_GetSectionThreeData | purpose unknown | [preserved](../notes/gcx-layout_2026-12-12.md) |
| `08DD6B9C–08E5F043` | 558,248 B | GCL body size, then procedure bytecode | high | [GCL linker](../tools/gclsubset/README.md) |
| `08E5F044–08E5FA6B` | 2,600 B | GCL main size, then main | high | GCL linker |
| `08E5FA6C–08E615EF` | 7,044 B | equipment and item records | medium | symbols/data.csv and C consumers |
| `08E615F0–08E8755B` | 155,500 B | scene messages, lists of message pointers and lists of step pointers | high | SceneMessages_GetEventMessage |
| `08E8755C–08E8791B` | 960 B | index of 240 director scenes | high | SceneMessages_GetEventMessage |
| `08E8791C–08E88143` | 2,088 B | script engine commands and runtime data | medium | symbols/data.csv |
| `08E88144–08FFFFFF` | 1.47 MB | **free** (zero padding) | high | |

## RAM

| Address | What |
|---|---|
| `03000000` | ARM helpers copied from `08000350` |
| `030035F0` | MP2K `SoundMainRAM` (from `0822F248`) |
| `03003A60` | `IntrMain` copy; interrupt table at `03003A10` |
| `030053F8` | pointer to global save data (raphaelr) |
| `03005E60…` | MP2K PCM mixing buffer |
| `02036FDC…` | palette fade work buffer (written by `08217xxx`) |

## Free-space / repointing notes for the translation

* The text bank is addressed only through the pointer table (offsets from a
  base), so it can be rebuilt anywhere and grow into the free space.
* Because the build is shiftable, assets can also simply grow in place: the
  linker moves everything after them and fixes every pointer.
