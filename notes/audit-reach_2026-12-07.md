# Audit of the reachability proof, and the fixes (2026-12-07)

Tags: #port #coverage #dead-code #tooling #audit

Lane wk-dead2, branch `claude/wk-dead2`, successor to wk-dead1
(`notes/unreachable_2026-12-07.md`). Static analysis only: no replay, no ledger rebuild, no
emulator. `src/`, `include/`, the port layer, `tools/pilot/` and `tools/portcov/rebuild.py` were
not touched; `coverage/*` was not regenerated.

## The auditor's findings (as reported to this lane)

An independent auditor tried to break wk-dead1's proof (`tools/portcov/reach.py`,
`tools/portcov/dead_code.py`, docs/BUGS.md D9-D12). Its findings, as given:

* **A. Broken on ARM code.** `src/lib/rfu/librfu_intr.c` is compiled as ARM
  (`// COMPILER: agbcc_arm`), but symbols/functions.csv marked only `IntrSIO32` and the three
  `Callback_Dummy_*` arm; six others were thumb, so gen/code.s decoded them as Thumb gibberish,
  `IntrSIO32` was emitted as raw bytes, and the real ARM calls were invisible to reach.py. By hand:
  `IntrSIO32` calls `sio32intr_clock_master` 08244A9C (bl at 08244A80), `sio32intr_clock_slave`
  08244D2C (bl at 08244A8C) and `Callback_Dummy_ID` 08245394 (at 08244A68); master and slave call
  `STWI_set_timer_in_RAM`, `STWI_stop_timer_in_RAM`, `handshake_wait`, `STWI_init_slave` and
  `Callback_Dummy_M`/`_S`. These nine are link code (they run whenever a Wireless Adapter session
  is live), not dead. So D9 should be 954, "+3 outside the C inventory" should be 0, and the
  expected never-called gain 302, not 308. An ARM-signature scan of every function start found no
  other mislabelled ARM code; four hand-written Thumb-to-ARM call stubs at 08219624-082196BC miss
  an `add r1, pc, #4` edge but only call IWRAM.
* **B. The recheck is weaker than the write-up says.** `dead_code.check()` raises only for the
  reviewed groups; the D9/D10 closure was recomputed and never checked. The "the game ran it, so it
  must be reachable" check existed only in `reach.classify()`, which the ledger build does not run.
  A lost edge silently grows "never called"; the six RFU functions would have moved from "needs a
  peer or hardware" to "never called" (frontier.py runs the dead check before the hardware check).
* **C.** `script_usage` decoded only the procedure table, not the `mainBlock` that
  `Script_RunMainBlock` runs (decoded by hand: 428 variable expressions, no commands, so D10
  stands).
* **D. D12.** 21 of the 25 coincidental words lie inside PCM sample bodies as tools/m4a.py walks
  them and 4 inside LZ77-compressed archive entries. A sound rule: exclude a word only if all four
  bytes are inside a walker-enumerated sample body (wave header + 16 to + 16 + size) or inside an
  LZ77 archive entry's compressed stream; for each excluded archive type show every reader
  decompresses the entry before use; scan the decompressed output as data (780 LZ77 entries,
  3.76 MB, zero words equal to a D9 or D10 function). symbols/rom_data.csv ranges are too coarse.
  With samples excluded: 25 more unreachable; with LZ77 entries too: 35; the note's "22" did not
  reproduce.
* **E. Wording.** The dead soft-float functions are the single-precision set plus `__cmpdf2`,
  `__truncdfsf2`, `__extendsfdf2`, `__make_dp`; the game uses double precision heavily.
* **F. Not checked:** Huffman/RLE archive entries (about 25 with non-LZ77 headers), save data,
  and the 16 functions the frontier calls never called although a matching word exists.
* **What held:** an independent decode of every Thumb bl/b/add-pc at every halfword of live code
  found no other missed target; 49 of 50 sampled D9 functions had no plausible reference; D11;
  five of the 299 staged-behind-unused-command functions.

## What this lane verified, and the fixes

**A: confirmed and fixed.** The six functions start with the APCS prologue `E1A0C00D E92DD8xx`
(`mov ip, sp; push {..., fp, ip, lr, pc}`), read from the ROM. Their mode is now arm in
symbols/functions.csv. That also removed the cause of `IntrSIO32`'s raw bytes: tools/disasm.py
had it in `NO_SEED` because seeding it tripped gbadisasm's `addr <= nextAddr` assertion (the
overlapping Thumb decode of its neighbours); with the neighbours ARM, seeding works and the entry
is gone. `make disasm` regenerates gen/code.s with real ARM for 08244A38-0824538C; the diff is
confined to that range plus four `@ =IntrSIO32` labels; reassembling the regenerated range alone
gives the ROM bytes; `tools/check.py src/lib/rfu/librfu_intr.c` says MATCH (7 functions, 2388
bytes). The integration needs a full ROM build (gen/code_sym.s changed). Counts reproduce the
auditor's: D9 960 → 954, outside the C inventory 3 → 0, never-called gain 308 → 302, link 410 → 416.

**B: confirmed and fixed.** `dead_code.proven()` (the ledger build path: frontier.py) now raises
when the closure fails any of three rechecks:

* `call_audit`: an independent decoder of the ROM bytes of every live body: Thumb `bl`, `b`,
  `bcc`, `add rN, pc` at every halfword; ARM `b`/`bl` and `add rN, pc, #imm` at every word of
  ARM-mode bodies (overlay targets outside their overlay ignored). It fails if a `bl`/ARM branch
  lands anywhere in a dead function, or a `b`/`bcc`/`add pc` on a dead function's first byte.
  Halfwords of an aligned word that points into its own body (a jump-table entry) are skipped for
  the short forms: *corrected by the second audit:* there are two hits on dead functions, not
  one: `Script_DecodeOperand`'s jump-table word 0821A7B6 at 0821A740, whose low half reads as
  `add r7, pc, #0x2D8` and lands on `Script_ReadVector32`, and one landing on
  `Script_ReadVector16`. References a reviewed group allows from its guarded callers are allowed.
* `mode_audit`: a functions.csv mode that disagrees with the `// COMPILER:` line of the C file
  defining the function, or a dead thumb-labelled function starting with ARM code (`E1A0C00D`,
  `stmfd sp!`, `bx rN`).
* `play_audit`: a dead function with an ordinary-play ROM agreement. Moved out of
  `reach.classify`; frontier.write_frontier passes the functions whose witness recipe has kind
  `play` (from the ledger's own agreement map), and reach.py runs `proven()` too.

On the pre-fix tree (old gen/code.s and modes) each check fires on its own: `mode_audit` with 12
failures (six mode mismatches, six ARM prologues under thumb labels), `call_audit` with the three
ARM calls at 08244A68, 08244A80, 08244A8C. On the current tree all three pass. Tests plant each
error (`tools/portcov/test_reach.py` `AuditTests`, including the RFU shape as a regression test).

**The veneer edge (A's stubs): fixed.** reach.py now follows Thumb `add rN, pc, #imm` (located in
the ROM by its encoding, since gbadisasm prints no address), and when `bx rN` follows, decodes the
target as ARM and adds its `b`/`bl`/`add pc` targets. The four ARM halves (0821962C, 08219654,
0821967C, 082196A4) and the four Thumb `pop {r0}; bx r0` returns are now reached; none was in the
C inventory, so no count moved.

**C: confirmed and fixed.** `script_usage` and `option_values` decode the main block too
(`Script_LoadScript`: body + body size + 8, file offset 0x8DD6B9C + 0x884A4 + 8). This lane's
decode finds 430 variable expressions and one procedure call (`proc_1290`), not 428 and none; no
native command and no `chara`/`command`, so D10 and the D12 data check are unchanged.

**D: implemented as stated, for samples and the terrain archive only** (`resource_rules()`,
rechecked on every build):

* Sample bodies: every DirectSound sample tools/m4a.py reaches from the song table, bytes
  header + 16 to header + 16 + size (programmable waves are not excluded). Reader: the m4a mixer
  (SoundMainRAM, an IWRAM copy) reads them as signed 8-bit PCM through the voicegroup's pointer to
  the wave header.
* Terrain archive AE6C, the compressed stream of each entry (start to start + compressed length).
  Reader proof: every C call of `ScriptProc_Start` passes a constant type (checked in the matched
  C); the type constant 0xAE6C is loaded only by `ScriptProc_Start` and `Terrain_LoadHP`, and the
  archive key 0xAF05 only by `ScriptProc_Start`; `Script_LookupArchive` and the directory 08614D6C
  are referenced only by `ScriptProc_Start`; `Terrain_LoadHP` passes the entry to
  `Terrain_UnpackHPResource` and uses only its result; that returns the entry as is only when it
  starts with "HP" and otherwise calls `LZ77UnCompWram` into EWRAM and returns the copy. All 528
  AE6C entries are valid LZ77 streams (tag 0x10, never "HP") that end inside their entry. All of
  that is a tool check (`_terrain_reader_failures` and the stream check).
* No pointer points into an excluded body: symbols/pointers.txt (emulator-seen pointer loads) and
  gen/pointers.txt outside the script image have no value strictly inside one; inside the script
  image the pointer scan's 139 hits into sample bodies are bytecode bytes, and the image's real
  32-bit operands (decoded) contain none. A scan of every aligned word is useless here: flag
  constants in literal pools (0x08808850 ...) fall into the 3.6 MB of excluded bytes by chance.
* The decompressed output of all 780 LZ77 archive entries (all types, 3,762,088 bytes) is scanned
  as data at every offset: a word equal to a function start there is a root. It adds no root today
  that the raw scan lacked; it exists so a compressed table could never hide a pointer.
* **Not excluded: the map archive C091.** Its readers do not all decompress: `Bg_LoadMapFromScript`
  (the `map` command, itself unused, D10), `PaletteFade_SetupBackground` and
  `PileDriver_InitBackground` hand the entry straight to `Bg_SetupLayers`, which reads it as a raw
  "MP" header, and their names are not constants; `BgGfx_LoadMapCached`, `NumericOverlay_Initialize`
  and `StatusScreen_Initialize` check for "MP" first. Missing for C091: a bound on the names those
  three raw readers can receive (every name they get is a raw MP entry). Its raw bytes stay
  scanned; its decompressed output is scanned too.

**Counts: 22, 25 and 35 reconciled.** 25 and 35 are closure-wide (every function, any agreement);
this lane reproduces both exactly: closure 1,311 → 1,336 with sample bodies excluded (+25) → 1,346
with every LZ77 archive entry excluded too (+35). In C functions without agreement they are +12
and +15. wk-dead1's 22 used a different, coarser rule (whole archives and the script image) that
this lane did not reproduce and that is unsound (it excluded raw MP maps and the bytecode). The
rule implemented here (samples + terrain only) gives closure +34, C without agreement +14 (D9 +12,
D10 +2), and lets D12 pass: of the 26 windows equal to `UpdateForcedDirection`, 1 is
`PassageBarrier_InitializeFromScript`'s reviewed literal pool, 21 lie in sample bodies, 4 in
terrain streams. The cell gate group moved from `CANDIDATES` to `GROUPS` (5 functions).

**E: confirmed.** The 22-function soft-float component is `__pack_f`, `__unpack_f`,
`__fpadd_parts_fp`, `__addsf3`, `__subsf3`, `__mulsf3`, `__divsf3`, `__fpcmp_parts_f`, the six
`__*sf2` comparisons, `__floatsisf`, `__fixsfsi`, `__negsf2`, `__make_fp`, `__make_dp`,
`__truncdfsf2`, plus `__cmpdf2` and `__extendsfdf2` among the unreachable: single precision and
the conversions; double precision is live.

**F.**

* *Huffman/RLE entries:* none is a Huffman or RLE stream any code decodes. Of the 1,136 archive
  entries, 356 are not whole LZ77 streams; 20 of them start with a byte in 0x10-0x3F (7 `anm`
  animation scripts, 13 CB05 sprite packages: the low byte of their leading u16 count, e.g.
  `anm 3D95` 0x28, CB05 `E03E` 0x30; `anm C102` starts 0x10 but is not a valid LZ77 stream).
  The code calls one BIOS decompressor only, `svc 0x11` (`LZ77UnCompWram`): no `svc 0x12`-`0x15`
  (VRAM LZ77, Huffman, RLE) exists, now a check in `resource_rules()`. All 356 stay scanned raw.
* *Save data:* not checked by this lane (a function address stored in SRAM and called after
  loading would be a root the ROM scan cannot see).
* *The 16 frontier functions: decided.* After the resource rule, 8 of them are proven dead by the
  closure. The other 8 are not: `AnimSprite_RenderCameraRelativeListArm` and
  `AnimSprite_RenderOverlayListArm` run in IWRAM at 03000CE8 and 03000F90, which the veneers
  0821964C and 0821969C call (`ldr r1, =0x03000CE8`), so they are live; `EffectManager_ClearGlobal`,
  `FallingObjectManager_ClearGlobal`, `LinkRecordPanel_RunCompletionScript`,
  `m4aSongNumContinue`, `m4aMPlayPanpotControl`, `m4aMPlayModDepthSet` have a data word equal to
  their address in bytes no rule excludes (at 08C62BEB, 08692CA5, 08E2BF61, 087F269C, 08833AD0,
  08B8B870 and others; `EffectManager_ClearGlobal` also twice in a decompressed entry), likely
  coincidences that no rule here can tell from pointers. frontier.py no longer has its own weaker "never called" rule: a function is never called
  only when `dead_code.proven()` says so, so these 8 leave "never called" at the next build.

## Counts

Ledger of `origin/main` (coverage/ledger.tsv as committed; 2,848 C functions without ROM
agreement), `reach.py`:

| Class | wk-dead1 | after A | now |
|---|---:|---:|---:|
| unreachable: static (D9) | 960 | 954 | 966 |
| unreachable: unused script command (D10) | 58 | 58 | 60 |
| proven groups (D4, D5, D7, D8, D11, D12) | 68 | 68 | 73 |
| link | 410 | 416 | 412 |
| data-selected | 769 | 769 | 759 |
| code-reachable | 583 | 583 | 578 |

Closure functions outside the C inventory: 3 → 0. Expected at the next ledger build (frontier
classes of coverage/frontier.tsv as committed, no ledger rebuilt): never called 794 → 1,099 (313 in:
195 from needs real play, 59 from needs a peer or hardware, 53 from stageable, 6 from near a save;
8 out, per F).

## Hand-off

* Integration: run one full ROM build (`build/boktai3.gba: OK`): symbols/functions.csv modes and
  tools/disasm.py changed gen/code.s and gen/code_sym.s for 08244A38-0824538C. Then rebuild the
  ledger when wk-diff8's rebuild.py lands; `proven()` now costs about 10 s more (resource rule,
  decoder).
* Tests: `build/venv/bin/python -m unittest discover -s tools/portcov -p "test_*.py"`.
* Open: a name bound for the three raw C091 readers (then C091 can be excluded: +1 function);
  save data as a pointer source (unchecked); the IWRAM overlay functions are roots, and could be
  reached instead through RAM-address words (03000000 + offset) to prove unused overlay functions
  dead.
