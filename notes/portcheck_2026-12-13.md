# Port check of batch 144 on main, 2026-12-13

Tags: #port #coverage #verification

## Hand-off

* Branch `claude/wk-portcheck` from main a25051ddc5 (PR 1257, batch 144). Pushed, no PR.
* **Do the batch's port claims hold on main?** Yes. 13/13 checkpoint movies match, the overdue
  balance matches through poll 4596, 35/35 shift-test screenshots are the same, `test_all.py
  --emu` passes, and the rebuilt ledger keeps every credit: ordinary play 7,941, staged 815,
  linked play 161, all unchanged; no recipe that agreed before now disagrees or desyncs.
* One thing was broken on main: `tools/portcov/judged.py --check` failed, so a ledger rebuild
  would stop. Six judged recipes' `notShown` lists named 15 functions the batch renamed
  (`*Consumable*` -> `*Accessory*`, `Inventory_SetFlag` -> `Inventory_RecordAccessory`). Fixed
  by mapping the names by address in `outcome_audit_c.json`, `outcome_judged.json` and
  `notes/stubtest/proposed_notshown.json` (commit ce86667bd1); no verdict changed.
* Next: (1) `judged.py --check` should run inside `test_all.py` (or the batch integration
  script), so a rename batch cannot break the register again unseen; (2) a rename tool
  (`tools/subsystems.py` or the symbol renamer) should rewrite `notShown` names along with
  source; (3) the two checkpoints in section 5.

## Setup (fresh worktree, `tools/worktree.sh --here`)

| Step | Time | Result |
|---|---:|---|
| `nice -n 10 make -j4` | 1:52 | `build/boktai3.gba: OK`, literal checks pass |
| `make gen/code_sym.s` | 0 s | up to date after the make |
| `tools/progress.py --markdown PROGRESS.md` (local, not committed) | 69 s | OK |
| `port/build_game.py` | 102 s | link OK, 0 undefined, 0 signature mismatches |
| `port/build_game.py --stub -j4` | 123 s | link OK, 0 undefined, 0 signature mismatches |
| `tools/assets/saves.py bank --make` (and `build/portcov/bank`) | 1 s | 83 saves each |
| `port/agent/gametypes.py -j4` | 26 s | 1800 types, 0 headers failed |

## The checks (start time, wall time, result)

1. **`python3 tools/test_all.py --emu`** (14:03, 8 min 48 s): all test directories passed.
   1,809 Python tests in 11 directories (11 skipped: 2 stub controls, 3 Studio ROM
   integration tests, 2 local-capture tests and others behind their own opt-ins) and the
   node suites in 8 directories. Ran after the judged-register fix above.
   * Extra, opt-in suites `--emu` does not turn on: `STUBTEST_CONTROLS=1` (tools/portcov
     test_stubtest, 21 tests) OK. `STUDIO_EXPERIMENT_ROM_TESTS=1` (tests/tools
     test_studio_experiments) had 1 failure, older than the batch: the test still expected
     `src/engine/iwram_arm_code/iwram_code.c`, a path gone since the 2026-11-26 layout.
     Fixed the expectation (commit ab3ee9ede4); 28 tests OK.
2. **Port against the ROM.**
   * `make port-verify` (14:03, 32 s, no cache in a fresh worktree): **13/13 checkpoint
     movies MATCH** (sealed-prison, san-miguel, world-map, lifeless-town-swords,
     lifeless-town-after-armor, lifeless-town-reset, ancient-tree,
     ancient-tree-inventory-glyph, white-forest, pirate-island, dark-castle, lost-paradise,
     credits).
   * `node tools/portcov/conformance/verify.mjs '^dark-loan-2391-'` (14:04, 8.5 s): "matched
     the loan, clock update and collection through poll 4596". **Holds.**
   * Extra: all 27 targeted outcome observers (`verify.mjs` with no filter, 14:16, 3 min 40 s):
     27 verified.
3. **`make shifttest`** (14:04, 1 min 32 s): **35 of 35 screenshots same** at shift 0x10000
   (new-game intro, save boot, save menus and field).
4. **Ledger.** `judged.py --check`: failed on main (above), clean after the fix.
   Rebuild: `build/venv/bin/python tools/portcov/rebuild.py -j3 --compare HEAD` (first
   started 14:03 at `-j2`, restarted at 14:38 with `-j3`, keeping the finished cache; the
   second run took 57 min: 1,099 recipes, 16 cached, replay 3,398 s). Every replay
   was rerun on the batch's port build (only 16 came from cache, 5 of them reused across
   the port change by the cache's own rule).
   * Credit: ordinary play 7,941, staged 815, linked play 161, the same as before the
     batch. Entered 9,467 (+1), entered only on the port 550 (+1). ROM evidence 1 different
     (the `t77-implicit-intro-control` negative control, first differing at tick 1632 as
     before), 887 match (+2), 195 port-only (+2), 16 unavailable.
   * Per function (`ledger.tsv`, by address): no `rom_agreement_kind` changed; 94 rows
     only renamed; 17 rows gained a `port-only` or staged kind next to what they had.
   * Per recipe (SUMMARY table): the same results for every recipe that existed, except
     `staged/E043` (Armor), which now closes at tick 2317 instead of 2373, still a match with
     its reviewed outcome. Four recipes are new: `actor/4A25`, `actor/AE71` (port-only) and
     `staged/4A25`, `staged/AE71` (match, no reviewed outcome, so no credit). They come
     from the batch's testbench catalog refresh, which turned TitleDisplay_Create (4A25) and
     BouncingBomb_SpawnFromScript (AE71, was `sub_080697C8`) from `command` into `spawn`
     entries; BouncingBomb_SpawnFromScript is the newly entered function. The same refresh
     renamed Armor's (E043) parameters, which changes the staged scenario; that is the likely
     reason for E043's earlier close (not traced further: the credit is unchanged).
   * So the batch's source retyping changed no behavior the ledger can see on the port:
     no typed field with a different width, signedness or padding showed up as a
     disagreement. Committed the rebuilt ledger (`coverage/`).

   * Added `tools/portcov/test_judged.py`: runs `judged.py --check` on the committed register
     inside `test_all.py`. Checked both ways: it fails with main's `outcome_audit_c.json` and
     passes with the fixed one.

## 5. The continuous pilot and the next two checkpoints

**State** (`tools/pilot/continuous/chain.json`, unchanged since 2026-12-09): 43 segments,
head `story-80-via-3522-cd23-3675-cd23-light-3522-3675` at frame 430,210 (poll 430,182),
story 80, scene 3532, red key taken. The story-82 run is still open: the exact next step in
`notes/pilot-continuous_2026-12-09.md` (a `WALK_TRACE=3559` dry run under a 30-minute
limit, to find where 3559's door walk hangs) has not been taken. The ledger rebuild
replayed `auto/pilot-continuous` on the batch's port with the same result as before.

**A finished-game save (second-playthrough code).** What it unlocks
(notes/play22_2026-12-10.md): the World Map's ninth entry and the "Attempt which rank?"
menu in 6385 (`WarpCircle_Appear`'s kind-11 circle) open only when GameState `lap`
(gs[0x59E]) > 0, and behind it the boss-rush copies 6399-6470 (6409 Hresvelgr, 6415 Sabata,
6421 Nidhoggr, 6425 Nidhoggr duel, 6431 Ratatosk, 6437 Vanargand). What it needs: a battery
whose `lap` is above zero, written by the game's own save after the credits (bank 0083 is
the credits scene, 6595); the honest route is to play bank 0083 through the credits on both
engines and keep the save the game writes, not to poke `lap`, since a poked save would be a
staged witness. Check first whether the credits path writes the save before the title
screen, and whether `tools/assets/saves.py write_sav` can capture it as a new bank entry.
Rank-dependent branches inside the boss code are not decoded yet, so the yield beyond
`WarpCircle_Appear` and the rush scenes' scripts is unknown.

**A save with the Pile Trap and an unbeaten Axe.** The Axe (2D30) in White Forest 3998
appears only while r708[0x148.5] = 0 (listing 4000 sets it on the win). About ten of its 25
unentered functions (the route-wander chain, `Axe_UpdatePursuit` and relatives,
notes/ledger18_2026-12-10.md) run only while the Axe carries the Pile Trap mark (flagsE4C
bit 0x10, set by `Axe_ConvergeRecoveryMotion`), which needs the Pile Trap (story >= 127)
while the Axe is still unbeaten. No checkpoint has both (notes/play25_2026-12-10.md): bank
0029 (3865, story 95) has the Axe unbeaten but no Pile Trap; bank 0030 has the Axe beaten.
Building it in ordinary play means a playthrough that skips the White Forest Axe (the room
is optional: 3992's CD23 leads in only while the flag is clear) and returns after story 127
with the Pile Trap; the continuous pilot could do that if its route is planned to leave
3998 alone. A shortcut (bank 0040 at story 127 with the flag cleared) would be a staged
battery and has to be labeled so.

## Not checked

* No stub test (`stubtest.py`) rerun beyond its control tests; the stall/desync credits
  (`shown_by_stall.tsv`) were not re-derived.
* The continuous pilot was not replayed outside the ledger's own recipe.
