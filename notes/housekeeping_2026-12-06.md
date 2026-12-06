# Housekeeping after the weekend run (2026-12-06)

Tags: #process #tooling

Cleanup lane `claude/wk-house`, branched from `main` at e1c3d5a071 (PR 1118).

## What was broken, and the fix

| Problem | Cause | Fix |
|---|---|---|
| Conflict markers in `notes/naturalize/nat-objects.tsv` (lines 3004 to 3033) | 6153e66047 reverted 4f03b6a08a, which had carried 22 log rows for other functions along with its own row; the revert conflicted | Kept every real row (the HEAD side, 27 rows); the reverted `u8 return type` row was already gone. No other markers in the tracked tree |
| `tools/test_all.py`: 4 of 7 suite directories failed | `python3` is now Homebrew 3.15 without capstone, pycparser or PIL; scope.py's venv re-exec then ran unittest's `argv[0]` ("python3.15 -m unittest") as a file | test_all runs the suites with `build/venv/bin/python` when it exists, as docs/SOURCE_LAYOUT.md already said |
| `tools/emu/test_key_ticks.py` (2 errors) | The shared `tools/emu/harness` that worktrees symlink was built on 2026-10-22 and has no `tick` command | Test unchanged (it is right). Built the worktree-local `build/emu/harness` (`make -f tools/emu/Makefile build/emu/harness`), which the test already prefers |
| `tests/test_check_cleanup.py` | SunClock now writes `gSunClock` directly, so the `c->hourA > 23` mutation no longer applied and the "bad" unit matched | Mutate `hourA > 23` and assert the mutation applied |
| `tests/test_concessions.py` Tree | The test used the legacy `literal_param_sites` inventory; the command line uses `literal_argument_sites`, which sees calls through included helpers. Five live `concession-ok(literal-param)` comments in the actor attachment units looked stale to the test only | Test uses the command line's finder. The comments stay (removing them raised literal-param by 5, checked) |
| `make shifttest` failed before comparing | The comparison step needs PIL; it ran under the system python3 | `tools/shift_test.sh` uses the venv python, prefers `build/emu/harness` when built, and now fails when no screenshot was taken (an empty set used to pass) |
| `tools/autopilot/story-skills.test.mjs` (3 of 40 failed) | Mocks older than the libs: `strikeTrapCells` (needs `g.addr`, `$.gTaskLists`), `fightTargets` (`axeArmorTargets`), `carryCoffin` (`where`, `dragHazards`) | Mocks given those members |
| `tools/portcov/replay.test.mjs` (all failed) | `mkdtemp` under `build/portcov/`, which a fresh worktree lacks | The test creates the folder |
| Linter error `single-use-macro` in `StatusScreen_FadeAndExit` | `PALETTE_EXTRACT_CHANNEL` became single-use when Palette_BlendRange (19b5366e62) dropped it | Extract red and green with the same macro as blue (separate channel locals); MATCH, no new warning |

## Results

* `tools/test_all.py`: before, 4 failing directories (tests, tests/tools, tools/emu,
  tools/live_translation); after, all 7 pass (686 + 294 + 6 + 2 + 9 + 20 tests; 5 skipped are
  opt-in integration tests). Node tests (`node --test`): autopilot movie-index and story-skills, portcov
  measure, movie_outcome, replay and romcache, pilot (17 of 17) and testbench all pass.
* `make`: `build/boktai3.gba: OK`. `make shifttest`: 35 of 35 screenshots the same.
* `make port-verify` (after `port/build_game.py`, `port/agent/gametypes.py`,
  `tools/assets/saves.py bank --make`): 13 of 13 checkpoint movies MATCH. The port build defines
  `UBFIX`, so the weekend's UBFIX blocks compile and replay.
* `tools/concessions.py`: errors 3 to 2; warnings 5,099 before and after; steering debt 4,940.
  The linter reports no `bad-ignore`, so no `concession-ok` comment is stale. The one compiler-kind
  allow (`spread_shot.c:229`, dead-code) was checked by removing it: the warning returns.
* PROGRESS regenerated: concession-free 99.992% to 100.000% (StatusScreen_FadeAndExit).
* docs/HANDOFF.md: two linter errors, and the port ledger's strict agreement rule as
  `coverage/SUMMARY.md` states it. README and ROADMAP say nothing about the ledger.

## What remains

* Two linter errors: the `volatile` reads of `gSceneLinkList` in TargetRegistry_RegisterActor and
  TargetRegistry_RegisterSceneActor. The analysis in [hard-sites](hard-sites_2026-11-23.md) stands:
  the ROM reloads the global after the store to `entry->next`, which needs the global in an
  aggregate with an alias set that conflicts with that member. Ten units read the global; not
  attempted here.
* The shared harness `~/git/boktai3-decomp/tools/emu/harness` is stale (2026-10-22). Anything that
  runs it by default misses `tick`, `holdt` and the newer commands. Rebuild it from the main checkout
  (`make -C tools/emu harness`) when no worker is running it. This lane did not touch it.
* `tools/test_all.py` runs only Python suites; the node tests above are run by hand.

## Dead tooling and scratch (step 6)

Scanned the 207 files added under `tools/portcov`, `tools/pilot` and `notes/` since 2026-12-04 for
files no other tracked file names. Removed nothing:

* `tools/portcov/stage_show.py`: unreferenced, but a documented filter for `stage_recipe.py` output.
* `tools/pilot/segments/worst-ending-finale-control.mjs`: unreferenced by name, but it is the
  tap-through-off control of `worst-ending-finale`, which the ledger credits.
* Unreferenced notes (`frontier-near-save-2`, `ledger-rebuild-3`, `pilot_2026-12-06`,
  `staged-frontier-5`) are run records, indexed by docs/INDEX.md.
* The recipe JSON files are ledger evidence.
