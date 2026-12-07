# Unreachable code, proven from the ROM (2026-12-07)

Tags: #port #coverage #dead-code #tooling

Lane wk-dead1, branch `claude/wk-dead1`. Reading and static analysis only: no replay, no ledger
rebuild, no emulator. `src/`, `include/`, the port layer, `tools/pilot/` and
`tools/portcov/rebuild.py` were not touched; `coverage/*` was not regenerated.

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
| D9 static closure | 960 (+3 outside the C inventory) | no reference chain from a root | `dead_code.unreachable()` on every ledger build; `reach.py` play check |
| D10 unused script commands | 58 (+299 credited staged-on-both) | registry/command row no instruction selects | `dead_code.unused_script_rows()` on every ledger build |
| D11 `CollectionBook_RefreshPage` | 1 | guarded call; r8 is 0 for the whole function | group "collection book page refresh", check `collection_book_page_flag` |
| D4, D5, D7, D8 (existing) | 67 | unchanged | unchanged |
| D12 cell gate kinds (candidate, not counted) | 5 | every `chara 71BA` `-t` is 17 or 9 | candidate in `dead_code.CANDIDATES`; data check passes |

Largest D9 groups (`reach.py --groups`): 68 link session functions, 22 soft-float library, 14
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
| unreachable: static (D9) | 960 |
| unreachable: unused script command (D10) | 58 |
| proven groups (D4, D5, D7, D8, D11) | 68 |
| link: link or wireless code, reachable | 372 |
| link: other code reachable only through link code | 38 |
| data-selected: reachable only through a data word (callback, state or registry tables) | 769 |
| code-reachable: a static call or address load from code the game runs | 583 |
| **Total** | 2,848 |

Link and wireless: 410 no-evidence functions need a partner (372 link code, 38 reached only
through it), separate from the 128 link-category functions that D9 shows are dead even with a
partner. "Link code" is by category and the frontier's hardware name rule; some of it (opening
the link menu alone) may run without a partner, so 410 is an upper bound.

**Expected change at the next ledger build** (frontier classes, from this tool's own count; no
ledger was rebuilt): never called 794 → 1,102 (+308: 193 from needs real play, 63 from needs a
peer or hardware, 51 from stageable, 1 from near a save). Needs real play 1,149 → 956, peer or
hardware 369 → 306, stageable 63 → 12. Agreement counts do not change: the 299 staged-agreed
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
  in sound or archive data), 2 IWRAM overlay functions (roots here), 2 link functions. The strict rule would keep them alive; no
  change was made (not this lane's check).
* **Coincidental words cost little overall:** excluding PCM sample bodies (`tools/m4a.py`), the
  resource archives and the script image from the word scan would add only 22 functions. It
  matters for guarded groups: it is the only thing blocking D12.

## Not decided, and what is missing

* **Cell gates (D12, 5 functions).** Data check passes. Blocked by 25 windows equal to
  `UpdateForcedDirection`'s address: 21 inside MP2K sample PCM bodies, 4 inside LZ77 terrain
  entries (archive AE6C). Needed: a checked rule that PCM sample bodies and compressed archive
  entries are never read as code pointers (the m4a mixer reads samples as s8 audio; the HP
  loader decompresses AE6C entries before use). With it, move the candidate into `GROUPS`.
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

## Hand-off

1. Rebuild the ledger once wk-diff8's `rebuild.py` lands; expect never called +308 as above. The
   frontier runs `dead_code.proven()`, which now includes the closure (about 5 s more).
2. Decide the PCM/compressed-data rule (D12): it is the cheapest next proof and would unlock
   other guarded groups whose addresses collide with sample bytes.
3. Count the 299 staged-only agreed functions behind unused commands with the dead in
   docs/DONE.md, and decide whether the frontier's per-function never-called rule should use the
   strict word scan (16 functions).
4. Next proofs by size: route-node decoding for monster state tables; player action-mode bounds
   for the sequence tables; the Axe field reader check; the player cue sender check.

Tests: `build/venv/bin/python -m unittest discover -s tools/portcov -p "test_*.py"` (37 pass);
`python3 tools/buglist.py` passes.
