# Unreachable code, proven from the ROM (2026-12-07)

Tags: #port #coverage #dead-code #tooling

Lane wk-dead1, branch `claude/wk-dead1`. Reading and static analysis only: no replay, no ledger
rebuild, no emulator. `src/`, `include/`, the port layer, `tools/pilot/` and
`tools/portcov/rebuild.py` were not touched; `coverage/*` was not regenerated.

**Corrected by the audit (wk-dead2, `notes/audit-reach_2026-12-07.md`).** Six ARM functions of
the RFU interrupt unit were labelled thumb, which hid `IntrSIO32`'s calls: D9 was 960, not 954,
and "3 outside the C inventory" was 0. The closure is now rechecked on every ledger build
(independent byte decoder, mode check, play check), the main script block is decoded, a resource
rule excludes PCM sample bodies and terrain LZ77 streams (D12 is now proven), and the frontier no
longer has its own weaker "never called" rule. The tables below carry the corrected counts.

## The tool

`tools/portcov/reach.py` (tests: `tools/portcov/test_reach.py`) builds a reference graph of the
whole ROM and prints one class per C function without ROM agreement:

    build/venv/bin/python tools/portcov/reach.py            # counts per class
    build/venv/bin/python tools/portcov/reach.py --list     # one line per function, with its rule or path
    build/venv/bin/python tools/portcov/reach.py --groups   # unreachable groups and the tables holding the rest
    build/venv/bin/python tools/portcov/reach.py --tsv OUT

Edges: every `b`/`bl` (now including `blo`/`bhs`) and code address load in `gen/code.s`, a
fallthrough from any body whose last instruction can continue, and every four-byte word in the
ROM at any byte offset equal to a function start, with or without the Thumb bit (plus aligned
words pointing into a body). A word inside a body is an edge from that function; a word in data
makes its target a root. Roots: the cartridge entry, the IWRAM and mixer overlays, and every
data-word target. Two agbcc facts narrow it: unaligned windows inside a C body are instruction
bytes, and a data word into the middle of a C function is no entry (library and INCLUDE_ASM code
keeps both). The run fails if a function the game ran in ordinary play (`rom_agreement_kind`
play) comes out unreachable; staged witnesses are not used as evidence of reachability.

`tools/portcov/dead_code.py` now proves, besides its reviewed groups:

* the static closure `unreachable()`: every function no root reaches once the groups are removed
  and the script table rows no instruction selects are not roots. `proven()` returns it, so the
  frontier's `dead_functions()` (and the next ledger build) classes these as never called;
* `unused_script_rows()`: decodes every instruction of the gcx script image (nested blocks and
  expressions included), fails if a `chara`/`command` key is not a constant, and returns the
  registry rows (08603300, 722 rows) and native command rows (0861418C, 08E8791C) that no
  instruction selects: 190 registry keys and 3 commands (`eval`, 0BB3, `map`);
* data checks for guarded groups (a fifth group field naming a function of `CHECKS`), a literal
  pool word of a reviewed guarded load is allowed, and `CANDIDATES`: groups checked and printed
  but never counted.

## Groups

| Group | Functions (C, no agreement) | Rule | Rechecked by |
|---|---:|---|---|
| D9 static closure | 966 (none outside the C inventory) | no reference chain from a root | `dead_code.proven()` on every ledger build: closure, byte decoder, mode and play checks |
| D10 unused script commands | 60 (+299 credited staged-on-both) | registry/command row no instruction selects | `dead_code.unused_script_rows()` on every ledger build |
| D11 `CollectionBook_RefreshPage` | 1 | guarded call; r8 is 0 for the whole function | group "collection book page refresh", check `collection_book_page_flag` |
| D4, D5, D7, D8 (existing) | 67 | unchanged | unchanged |
| D12 cell gate kinds | 5 | every `chara 71BA` `-t` is 17 or 9 | group "cell gate forced and conditional updates", check `cell_gate_flags`, resource rule |

Largest D9 groups (`reach.py --groups`): 69 link session functions, 22 single-precision soft-float, 14
wireless uni-packet path, the slash/homing pool (11), fragment pools (9 and 8), the spread shot
pool (7), the red-pulse/white-flash palette effect (7), the segment collider (6), the screen
orbit effect (6). Debug-only code among them: `Vanargand_UpdatePartDebugControls` and its nudges,
`Solar_UpdateDebugIntensity`.

Largest D10 groups: `ScriptActor_StartAimSequenceFromScript` (CAFE) and the directional sprite
effect under it (3), the scrolling background command queue (D285), the orbit background camera
hold/release (DDF8, 2924), the moving platform release (5844), Sabata rider reset (4260),
`Engine_SoftResetFromScript` (138E), `Password_DecodeWordList` (C673; the shipped password menu
uses BC12, not this command).

## Counts for all no-evidence functions

Ledger of `origin/main` at `5bc01765b1` (2,848 C functions without ROM agreement), classes from
`reach.py`:

| Class | Functions |
|---|---:|
| unreachable: static (D9) | 966 |
| unreachable: unused script command (D10) | 60 |
| proven groups (D4, D5, D7, D8, D11, D12) | 73 |
| link: link or wireless code, or reachable only through it | 412 |
| data-selected: reachable only through a data word (callback, state or registry tables) | 759 |
| code-reachable: a static call or address load from code the game runs | 578 |
| **Total** | 2,848 |

Link and wireless: 412 no-evidence functions need a partner (link code, or reached only through
it), separate from the link-category functions that D9 shows are dead even with a partner. "Link
code" is by category and the frontier's hardware name rule; some of it (opening the link menu
alone) may run without a partner, so 412 is an upper bound.

**Expected change at the next ledger build** (frontier classes, from this tool's own count; no
ledger was rebuilt; corrected): never called 794 → 1,099 (313 in: 195 from needs real play, 59
from needs a peer or hardware, 53 from stageable, 6 from near a save; 8 out, the functions the
frontier's own weaker rule called never called and the strict rule keeps alive). Agreement
counts do not change: the 299 staged-agreed
functions behind unused commands stay agreed (the frontier skips agreed functions).

## Item 2: D4 and the entered-without-agreement leftovers

Consistent. The eight D4 functions the port's testbench enters are in the proven group "scene
particle pool" and the frontier classes them never called (SUMMARY: "8 entered on the port
only"). The four entered without agreement (`Ivy_OnUpdateIdle`, `MessageActor_WaitForState5D`:
data-selected; `SceneActorReaction_ApplyCategoryDamage`, `StoryCharacter_StartAnimStep`:
code-reachable) are not dead by any rule here and stay "entered on the port, no agreement".

## Findings beyond the work list

* **299 staged-only credits are for code the game cannot run.** Every one of them is reached
  only through one of the 190 unused registry keys (staged recipes call `command KEY` directly).
  The agreement is genuine port-vs-ROM evidence, but these functions are D10 dead code. For
  docs/DONE.md: they should count with the dead, not toward "reachable agreed".
* **The frontier's per-function "never called" rule is weaker than dead_code's.** It reads
  `gen/pointers.txt`/`symbols/pointers.txt` only. 16 functions it calls never called are
  reachable in this graph: 12 through a word equal to their address in data (mostly unaligned,
  in sound or archive data), 2 IWRAM overlay functions (roots here), 2 link functions.
  *Decided by wk-dead2:* 8 are now proven by the resource rule; the frontier's own rule is gone,
  so the other 8 leave "never called".
* **Coincidental words cost little overall:** *corrected by wk-dead2:* the "22" did not reproduce.
  Excluding sample bodies adds 25 closure functions (12 C without agreement); excluding every
  LZ77 archive entry too, 35 (15). The implemented rule (samples and terrain only) adds 34 (14)
  and unblocks D12.

## Not decided, and what is missing

* **Cell gates (D12, 5 functions).** *Done by wk-dead2* (resource rule; now a group).
* **Axe hold and release (`Axe_UpdateDamageSpin`, `Axe_ReleaseAndIdle`).** Only
  `SceneActorReaction_SetMotionMode` reads `heldControl`/`releaseControl`, and its address is
  loaded only by the Octopus, Ivy, Mimic, Golem and Vorn init code (`TargetRegistry_RegisterActor`
  with their own placement). Missing: a check that no other code reads those two fields by offset
  (a field-offset reader scan over the matched C or the disassembly). Then a guarded group with
  `Axe_Init` as the reviewed caller.
* **Player cues 41 and 42 (`PlayerCue_Motion17`, `PlayerCue_Motion17Variant2`, and
  `Player_UpdateThreePhaseBaseAnimationAction` if nothing else installs it).** By hand: kind-2
  messages in the cutscene tables (`tools/assets/cutscenes.py`) use commands 0-8, 11-14, 17, 19,
  23, 24, 28-30, 32, 35, 36, 39, 40, 47, 49-51 only; script `command DDD0` sends kind 2 only with
  commands 1 and 35 (procedure 1679 always passes kind 5); the C senders of `SceneMessages_Send`
  are `ResultMenu_SendCommand` (commands 1, 49, 52-55), `CoffinBike_StopWithMessage` (kind 4),
  the two Nidhoggr duel senders (kind 5) and `Player_SendSceneMessage` (D9 dead). Missing: that
  last part as a tool check. Cue 31 (`PlayerCue_StateMotion`) is reachable: the pile driver
  calls it directly. So of the six sequences frontier12 named, at most sequence 17's starters
  are dead; sequences 9, 13, 14, 16 and 18 stay data-selected (player sequence tables
  08610B70, 08610C0C, 08610D88).
* **Ghoul, Bee and Golem states.** They are data-selected through per-monster route-phase and
  control tables (`gUnk_08605C9C`, `gUnk_08605CF0`, `gUnk_08605D08`...), indexed by route-node
  action bytes and script commands. Missing: a decoder of route nodes (which action bytes each
  stage's routes use) to bound the indices, like D6 did for Armor kinds.
* **The 769 data-selected functions** sit behind tables that `reach.py --groups` ranks: the Ivy
  registry entry DB8D (49), the player sequence tables 08610C0C/08610D88/08610B70 (44/40/34), the
  link player mode tables 08E87A10/08E87A90/08E879D8 (28/27/27), 08604F08 (23), 0824F014 (17).
  Each needs its selecting value bounded (enemy kind, action mode, route byte).

## wk-dead3: the data-selected tables (branch `claude/wk-dead3`)

Static analysis only; no ledger rebuild, no replay. The second audit's fixes came first
(`notes/audit-reach-2_2026-12-07.md`); the counts below are from one run of `reach.py` on this
branch (base `54ed80daea`).

New tool: `dead_code.field_accesses(code, lo, hi, callees, returns, exits, argument)` tracks
constants and base + offset values through every function of `gen/code.s` (states merged at
labels, a `cmp rX, #K; beq` side fixing rX, call results from `returns`, high registers; loop
heads and jump-table targets forget everything) and lists every load and store that overlaps a
field offset, every call of named setters with the constants their argument may hold, every place
the field's address is handed to a call or stored, and (with `exits`) a function's return values.
It found every C write of `Player.tetherMode` (17 store sites) and resolves all 435
`ScriptProc_Start` types. Limits: an address computed in another function without the field's
own offset, or through a loop, is not seen; offsets common to many structures give many
other-structure hits that need the matched C's types to tell apart.

| Table (functions behind) | Index | Result |
|---|---|---|
| 08610B70 / 08610C0C / 08610D88 player sequence tables (34/44/41) | `Player.tetherMode` (+0x457) | **row 16 proven never selected**: group "player charged burst sequence", 13 functions, data check `player_sequence_16`, docs/BUGS.md D13. Every other row with functions is a value some writer sets (0-15, 17-38). |
| registry key DB8D (49) | script key, used | all selectable (Ivy is placed by scripts) |
| 08E87A10 / 08E87A90 (28/27) | `Player_SelectInputMode` (tetherMode, or 21, 29, 30), and 31/32 | rows with functions (0-4, 7, 13, 17, 24-28) are all tetherMode values some writer sets: treated as selectable (by reading, not a tool check) |
| 08E879D8 (27) | a player byte loaded in `Player_InitializeActionState` | undecided: field and writers not collected |
| 08604F08 (23) | requested scene-actor state (`SceneActors_TryApplyRequestedState`, 1-40) | undecided: the requested state comes from script commands and C; needs the script operand decode per command |
| 0824F014 (17) Armor behavior | Armor +0xB3C | all selectable: setter calls pass 0-43 and 45, every row with functions is among them |
| 08605BB0 (16) route sprite pool | loop over pool slots | undecided (index is the slot kind; writers not collected) |
| 08604E44 (13) scene actor phase | +0xAE of a scene actor | undecided: offset 0xAE is shared by many structures; needs type-aware filtering |
| 0824F67C (13) scene effect | SceneEffect +0x157 | all selectable: stores set 1-8 (and 0 at init) |
| 08610734 (12) pair slot pool | slot bit loop | undecided |
| 086136A8 (12) timed effect | entry +0x48 (word) | undecided |
| 08605C9C / 08605CF0 ... Ghoul, Bee, Golem | route-node action bytes and control states (tables stored in the actor at +0x284 / +0x29C, read by the shared route code) | undecided: needs the route-node decoder (which action bytes each stage's routes use) and the readers of the stored table pointers |
| player cues 41 and 42 (3 functions, code-reachable) | message command byte | **candidate** "player cues 41 and 42" (checked every build, not counted): all C senders of `SceneMessages_Send` reviewed by tool (constant commands or receiver kinds), every `command DDD0` `-a` constant and never 41/42, every cutscene message walked strictly. Missing: ten cutscene starts take their first step from the script local `r700[0x2b0]`; its plain assignments are constants, but indexed r700 writes with variable indices, command reference outputs and C writers are not bounded, and which assigned value is live at each start needs control flow (from the global set cutscene 239 walks off its step list). |
| Axe hold and release (`Axe_UpdateDamageSpin`, `Axe_ReleaseAndIdle`, code-reachable) | group +0x23C/+0x240 (actor +0x610/+0x614) | undecided: the tracker finds 14 word readers at actor +0x610/+0x614 and 14 at +0x23C/+0x240 (Ghost, menus, save screens, ...) plus address escapes; each must be shown to be another structure by type. |

Counts per class (2,848 C functions without ROM agreement):

| Class | Before (main `54ed80daea`) | After (`claude/wk-dead3`) |
|---|---:|---:|
| unreachable: static (D9) | 966 | 957 |
| unreachable: unused script command (D10) | 60 | 58 |
| proven groups | 73 | 81 (D13 +13, D12 demoted -5) |
| link: needs link hardware or a partner | 412 | 415 |
| data-selected | 759 | 754 |
| code-reachable | 578 | 583 |

The D9/D10 drops come from the checked resource rule (spans some word points into stay data):
13 functions moved to data-selected or link; see the second audit note for the list.

## Hand-off

0. (wk-dead3) Next table proofs, in order of size: the Ghoul/Bee/Golem route-node decoder; the
   player cue start variable `r700[0x2b0]` (a write-set analysis of the script image's indexed and
   reference writes would promote the candidate); type-aware filtering for field_accesses (the C
   types of each function's base register) to settle the Axe fields and the shared offsets
   (0xAE, 0x157). `field_accesses` with `bound`-style queries makes each a few minutes once the
   index field is known.
1. Rebuild the ledger once wk-diff8's `rebuild.py` lands; expect never called 794 → 1,099 as above.
   The frontier runs `dead_code.proven()` (closure, rechecks, resource rule: about 15 s).
2. (Done by wk-dead2: the resource rule; D12 proven.)
3. Count the 299 staged-only agreed functions behind unused commands with the dead in
   docs/DONE.md. (The 16 frontier functions: decided by wk-dead2.)
4. Next proofs by size: route-node decoding for monster state tables; player action-mode bounds
   for the sequence tables; the Axe field reader check; the player cue sender check.

Tests: `build/venv/bin/python -m unittest discover -s tools/portcov -p "test_*.py"`;
`python3 tools/buglist.py` passes.

## wk-dead4: terrain words, the cue variable, the link split (branch `claude/wk-dead4`)

Static analysis only. Every count below is from one run of `reach.py` and `dead_code.py` on
`0bec737a9c` (this branch, merged with origin/main `6576472e7c`), after regenerating
`gen/code.s` with `tools/disasm.py`: the worktree's copy predated six STWI/SIO functions turning
ARM in functions.csv, and with it `dead_code.proven()` failed its call recheck (IntrSIO32's
`arm b` into "dead" sio32intr_clock_master). That was a stale file, not a hole.

**1. D12, decompressed terrain words (stays a candidate).** New
`dead_code.terrain_data_failures()`: a whole-program, context-sensitive taint tracker over
`gen/code.s` that follows every value derived from the unpacked AE6C copy (the result of
`Terrain_UnpackHPResource`; loads of the terrain map's fields +4/+0xC/+0x10/+0x14 through
`gTerrainMap` 0x030052F4, tagged grid/boxes/paths/nav), with label joins to a fixpoint, stack
slots (and stack-passed arguments: a caller's tagged slots reach every stack load of the callee),
`cmp rX, #0; beq` zeroing, call-veneer detection and `gen/code.s` continuation pieces merged
(`sub_08124240` is the tail of SpreadShot_ResolveTerrain). It fails on a terrain word that is
called, branched to, passed to an indirect call (in r0-r3 or on the stack) or to code outside
`gen/code.s`, stored to memory, or a terrain pointer stored outside the setters, and on a function
that does not converge. Result: 581 functions followed, 81 sites in the grid, paths and boxes
sections (route structures keep path pointers; callbacks get grid values), none in the nav section; one site cleared by hand from the C types (`Trap_UpdateProbeContacts` stores
`gTerrainMap->traps[i].serial`). All 6 decompressed windows of `PassageBarrier_UpdateForcedDirection`
lie in nav-mesh sections (`terrain_windows()`, printed by `dead_code.py` as "clean"). Not
promoted, because (a) section attribution assumes no grid/box/path reader runs past its section
into the nav meshes and that the map is reached only through `gTerrainMap` (by hand), and (b) the
group also fails on 19 raw windows in PCM sample bodies that `checked_exclusions()` keeps as data
because other data words point into them (for example 08CB1DC4 into 0829C448-082A0416, a
cascade through graphics and other samples). docs/BUGS.md D12 says so. Tests:
`test_tables.TerrainDataTests` (a nav word called through a veneer, passed to an indirect call,
stored, assembled from halfwords, spilled and reloaded, in a loop, through a callee; the grid is
its own section; window placement; the game's nav section is clean).

**2. Player cues 41 and 42 (stays a candidate).** `script_blocks` decodes `r700[OFF]:tT` as byte
OFF of the local region with type sizes from `Script_WriteTypedVariable` (1/6 s16, 2/3 byte, 4 bit,
8 three bytes, 9 word); `r700[0x2b0]:t1` is the s16 at 0x2B0-0x2B1, and `r700[0x2af]:t2` next to it
is a separate byte. New `cue_variable_writes()` lists every operand that may write those bytes
(plain, bit, constant-index and variable-index elements; outside a parenthesized expression or as
an `=` target): 20 constant assignments (values 3, 4, 5, 6, 8, 9, 10, 12, 14, 15, 17, 18, 28), the
10 cutscene starts that read it, and 31 indexed operands in procedures 964, 1802, 1804, 2195-2197,
2477 and 6362 whose index is a variable the decoder cannot bound (the VM never checks the element
count). In C only six functions load `gScriptLocalVariables` (0x02000700), all descriptor-driven
or the clear (`LOCALS_USERS`, checked). `cue_global_walk()` walks all ten starts from every
assigned value and 0, with no liveness: no walk sends cue 41 or 42, but cutscene 239 from 14, 15,
17, 18 or 28 runs off its step list (step 253 holds 8959, not a list). Missing: bounds for the 31
indices (a value-set analysis of r700[0x151], [0x1fa], [0x286], [0x287], r708[0x2b9] and the
`arg1` callers), and liveness that keeps 14-28 away from 239's start (procedure 12015 stage 4 reads
the variable that procedure 12016, called from 12017, sets to 4 or 8; the stage counter
r700[0x119] and the variable are shared by all ten sequences). The region is cleared only by
`Script_ClearLocalVariables` (called from `Script_ResetLocalVariables`); when that runs relative to
these sequences was not checked, so "0 at start" is also an assumption. Tests:
`test_tables.CueVariableTests`.

**3. Ghoul, Bee and Golem state tables (not started as a proof).** The tables set by
`Ghoul_SetActionHandlers` (08605C9C, `callbacks284`), `Ghoul_SetBehaviorTable` (08605CF0,
`callbacks29C`) and Bee's 08605D64/08605D9C are indexed by `behavior2AA` (actor +0x2AA), not by a
route-node byte. `field_accesses` finds 690 stores: constants 0-24 and 64 from shared and
per-monster code, and 26 that restore `saved.behavior` or a selected local. Every row 0-24 of
those tables is stored by some writer, so a global bound proves nothing; a proof needs the writer
set per actor kind (which stores can run on a Ghoul), i.e. the type of the actor pointer at each
store, the same gap as the Axe fields.

**4. The link class split.** `reach.link_split()` follows direct calls (and an RFU request's own
`rfu_CB_` callback loads) from reviewed hardware-only seeds (adapter ID check and reset, API init,
`RfuManager_Init`/`_StartConnect`/`_Update`, the parent and child search screens) and stops at
reviewed partner gates (connect to a found parent, `RfuManager_StartChildConnect` behind
`availablePeerCount`, connection recovery, send/receive, master-slave change, received-packet
analysis). Seeds and gates are names chosen by hand; unknown names fail; tests
`test_reach.LinkSplitTests`. Also: the six `EEPROM SDK V124` functions were classed link by the
hardware name rule (`Eeprom_*`); they drive the save chip, so `is_link()` now excludes EEPROM and
RTC names and they are code-reachable.

| Class | Before (wk-dead3, `6576472e7c`) | After (`0bec737a9c`) |
|---|---:|---:|
| unreachable: static (D9) | 957 | 957 |
| unreachable: unused script command (D10) | 58 | 58 |
| proven groups | 81 | 81 |
| link: needs link hardware or a partner | 415 | 409 |
| of which: needs link hardware only | - | 56 |
| of which: needs a partner (upper bound) | - | 353 |
| data-selected | 754 | 754 |
| code-reachable | 583 | 589 (+6 EEPROM) |

Candidates (checked and printed, not counted): cell gates (5 functions), player cues 41/42 (3).

**5. Axe hold/release fields:** not started.

### Hand-off (wk-dead4)

1. D12: the remaining gaps are the PCM cascade (a rule for which data words are read as
   pointers, or a reviewed list of the words that drop the 19 sample bodies) and a tool bound
   that grid/box/path readers stay in their sections (their indices come from the data's own
   counts and from clamped positions). The nav check itself runs on every `dead_code.py` run.
2. Cues 41/42: a value-set analysis over script variables (constant writes, copies, indexed
   writes with bounded indices) would bound the 31 indices; then liveness for procedure 12015.
3. Monster state tables and Axe fields: both need the C type of the base pointer at each store
   (type-aware `field_accesses`), e.g. from the matched C's declarations per function.
4. The link seeds and gates are a reviewed list; an emulator run with an adapter and no partner
   (ROM agreement in `ledger.tsv`) would check the hardware-only side.

## wk-dead5: per-kind writer sets for the monster state field (branch `claude/wk-dead5`)

Static analysis only. **Nothing promoted**: the attribution tool exists, is tested and runs on
every `dead_code.py` run, but under its sound rules no row of any state table is proven never
selected. Counts at the end are from one run on this branch.

**The tool: `tools/portcov/kind_writers.py`** (tests `test_kind_writers.py`, 15, each plants a
way a value could reach a table). `field_accesses(selves=True)` now also tracks the function's
own actor (r0 at entry, through copies, constant offsets and callee-saved registers; forgotten at
loop heads), tags every store with whether its base is that actor, and lists every `bl` / tail `b`
to a function (with "r0 is the own actor") and every literal load of a function's address. The
default behavior is unchanged (all earlier tests pass). On top:

* **Tables** (`tables`): a constant ROM address stored into one of the five slots the matched C
  indexes by `behavior2AA` (+0x284, +0x288, +0x28C, +0x294, +0x29C; read by hand from
  `struct RoomActor` and the dispatchers; +0x27C/+0x280/+0x290/+0x298/+0x2A0 are indexed by
  `state2A8`/`phase2A9`). 56 tables found. Each table is its own kind. A non-constant store into a
  slot offset is a problem (it could move a table, and the field with it, to another actor).
* **Kinds of a function** (`kinds`, a fixpoint): a ROM word equal to F's address (any byte offset)
  gives the kind of every table that starts at most 255 words before it (the index is a byte and
  nothing bounds it yet), ALL anywhere else (literal pools included); a `bl`/`b` from G gives
  kinds(G) only if r0 is G's own actor, else ALL; a literal load of F gives ALL; a function with no
  entry found is ALL.
* **Writers** (`writers`): a store to +0x2AA through the own actor writes to kinds(F), any other
  base writes to ALL; a store whose value is not a constant set, or an escape of the address, is
  unknown and blocks every table it may reach.
* **Linked tables** (`predecessors`): an install of table K by F on its own actor links K with each
  of kinds(F), in both directions (the actor brings its field value in, and keeps its other
  slots' tables), transitively; an install through any other base links K with ALL.
* **Readers**: only the five reviewed dispatchers may load a slot (`REVIEWED_READERS`, by hand:
  each is `slot[behavior2AA]` called through `Callback_InvokeActor(actor, ...)`, assumed by hand
  to call fn(actor)); five functions are reviewed BY HAND from their C as other structures
  (`OTHER_STRUCTS`: SceneActorProfile, Vanargand's DepartureActor); a stale review is a problem.

Where it rests on C read by hand: the slot list and the dispatchers; `Callback_InvokeActor`
passing the actor; the five other-structure functions. Not seen by construction: a field address
computed without its offset in the same function or through a loop (inherited from
`field_accesses`), ARM code, decompressed resource words.

**Why nothing is proven (blockers, in order of weight):**

1. **Entry attribution is almost all ALL**: 11,563 of 11,854 functions. Monster code installs its
   callbacks by literal into its own actor's other slots (`Ghoul_Init` loads
   `SceneActorTarget_TryStimulusRoute`, `Bat_ResumeSavedTarget`, ...; `Dog_Init` loads
   `Dog_ChooseReactionBehavior`), and literals count as ALL. Next rule: a literal stored into a
   slot of the function's own actor whose (reviewed) reader invokes it with that actor gives
   kinds(installer). Needs the reader list for every callback slot of `struct ChaseActor`.
2. **Carried values**: every monster init is entered from a spawn literal (ALL), so every table
   install links to ALL and the field value an actor brings in is unbounded. Needs: each init
   stores +0x2AA (or the allocation clears it) before the first dispatch, as a dominance check,
   and the install functions (`Ghoul_SetActionHandlers`, `Ghoul_SetBehaviorTable`,
   `Bee_InitActionPreset`, `Bee_InitReactionHandlers`, `SceneActorBehavior_InstallCallbackTables`
   for Golem and the shared defaults) attributed by rule 1.
3. **26 stores of unknown value**: the restores (`SceneActorReaction_Restore*`,
   `SceneActorRegistry_RestoreActorDefaults` and four other registry functions,
   `Actor_RestoreSnapshot`, `ActorTrail_RestoreSavedState`, `Ghoul_ResumeDelayedChase`,
   `Golem_ResumeDelayedRoute`, `Golem_UpdateRevival`, Mummy/Dog/Vorn/Bat equivalents,
   `FloorTrap_ApplyContactEffects`, `Ghost_DecelerateMovement`). Needs a value-flow check that
   each saved slot holds only earlier values of the same field or constants. The slots seen: the
   three `SceneActorReaction_Restore*AfterDelay`/`AndClearRestart` reload actor +0x46A;
   `SceneActorRegistry_RestoreActorDefaults` copies a byte at +0x121 of a record in a loop;
   `SceneActorReaction_RestoreAfterTurns` stores byte 6 of a pointed-to record (a script operand?);
   the registry `DefeatActorsFromScript` / `HaltPlacementFlagged` / `ResetEligible` stores are
   loop-carried registers.
4. **55 problems in 29 functions**: non-constant stores and loads at the slot offsets in other
   structures (SceneActorGraphics, Count, MessageWindow, ScreenLayers, PileDriver, Vanargand ...).
   Each needs a C-type review like `OTHER_STRUCTS`, or a tool that reads the type of the base
   from the matched C (the build has no debug info: `build/boktai3.elf` has no `.debug_*`).
5. **Row extents**: the tables are packed (08605C9C runs into 08605CF0; the Vorn, Mummy, Dog
   tables lie within 255 words of Ghoul's), so with no index bound a Vorn row is also a Ghoul row
   and its writers count for Ghoul. Breaking it needs a fixpoint (assume the bound, attribute,
   recheck) that a tool verifies.

**Per table** (from a query of the tool's attribution on this branch, carried values ignored; not a proof):

* Ghoul 08605C9C (+0x284, 19 rows) and 08605CF0 (+0x29C, 10 rows): every row index is stored by a
  writer that may reach a Ghoul. With own-kind attribution only, rows 9, 11 and 17 have no Ghoul
  writer; their writers are ALL through rule 1 (`Axe_ConvergeRecoveryMotion` by literal in
  `Axe_Init`, `SceneActorTarget_TryStimulusRoute` by literal in `Ghoul_Init`, ...). Row 18
  (`Ghoul_UpdateAimedDiscControl`): its global writers are `Vorn_UpdateRouteApproach`,
  `Mummy_UpdateDescriptorPursuit`, `Dog_UpdateProbeApproach` (each attributed to its own table,
  but within 255 words of 08605C9C: blocker 5) and `Dog_ChooseReactionBehavior` (ALL: blocker 1).
* Bee 08605D64 (+0x284: one function row, then data 2, 3, 4, ...) and 08605D9C (+0x29C, 14 rows):
  rows 9 and 11 of 08605D9C have no Bee writer; blocked like Ghoul's. Note: 08605D64 rows 1-8 are
  small integers, so a Bee dispatching through +0x284 with +0x2AA in 1-8 would call a data word;
  shared writers store 1-8, so either they never run on a Bee in that state or there is a guard.
* Golem installs only the shared defaults (`SceneActorBehavior_InstallCallbackTables`:
  08610838 +0x284, 08610890 +0x29C, and the +0x288/+0x28C/+0x294 defaults), shared with every
  monster, so it has no table of its own to bound.
* Skeleton 086060B4 rows 25 and 26 (`Skeleton_BeginStationaryPursuit`,
  `Skeleton_HandleVisibilityRequest`): no writer anywhere stores 25 or 26; open under the sound
  rules too, blocked only by the unknown stores (3) and the problems (4). No aligned word in the
  ROM points at 08606114-0860611F, so they are rows 24-26 of 086060B4 (row 27 is data). Since no
  writer of any kind stores 25 or 26, these two need no kind attribution at all: bounding the 26
  unknown-value stores (blocker 3) and clearing the 55 slot-offset problems (blocker 4) would
  prove them. This is the nearest proof.

**Axe hold/release fields: not done.** Same gap: the 28 other readers at +0x610/+0x614 and
+0x23C/+0x240 need the base's type; with blocker 1 solved, `selves` + `kinds` would separate
readers on the Axe's own actor from the rest, but the other-structure readers still need C types.

Counts from one run of `dead_code.py` and `reach.py` at `cba0c3644e` (gen/code.s regenerated
with `tools/disasm.py` first; the stale copy failed the call recheck as in wk-dead4): all six
groups PROVEN, resource rule HOLDS, kind writers 0 rows proven; classes unchanged from wk-dead4:
static 957, unused script command 58, proven 81, link 409 (56 hardware only, 353 partner upper
bound), data-selected 754, code-reachable 589 (2,848 in all).

### Hand-off (wk-dead5)

1. Rule 1 (callbacks installed by literal into the own actor's slots, with reviewed slot readers)
   is the lever: it should turn most monster functions from ALL into their kind. Then rule 2 (an
   init dominance check for +0x2AA) and rule 3 (saved-slot value flow).
2. A C-type reader for the base of each access (parse the matched function's parameter and local
   declarations, map the store's C expression to its struct) would retire `OTHER_STRUCTS` and the
   55 problems; the build emits no DWARF, so it must come from src/ and include/.
3. Then the Skeleton rows 25/26 and the Ghoul/Bee rows above are the first candidates.
