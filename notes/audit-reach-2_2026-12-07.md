# Second audit of reach.py / dead_code.py (2026-12-07)

Tags: #port #coverage #dead-code #tooling #audit

The third independent audit (of `main` at `54ed80daea`) found no function wrongly proven dead,
but a hole in a check and several errors. Fixed on branch `claude/wk-dead3` (lane wk-dead3); every
count below is from one run of `reach.py` on that branch.

## The auditor's findings

1. **Hole: a wrong resource exclusion could grow the dead set unnoticed.** An exclusion planted
   over the real two-entry callback table at 08604B48 (`BatFlockBat_Launch`,
   `BatFlockBat_ApproachTarget`) passed: the pointer check ignored a pointer to the exact start of
   an excluded span, and the pointer maps hold only 553 locations in the code region against about
   50,000 literal-pool words. The dead set grew by 2.
2. **Group checks ignored decompressed words.** D12's `PassageBarrier_UpdateForcedDirection`
   matches 6 windows in decompressed terrain entries (1134, 1136, 1189, 6E25, 8B33, D25F), which
   the closure counts as roots.
3. `SaveMenu_UpdateSaveFailure` was data-selected only through a coincidental word in decompressed
   map entry C091 A68E (+1313); its real path is the link save chain under `LinkScorePanel`.
4. **The link class label.** 3 of 10 sampled link functions run on one console with a Wireless
   Adapter (`rfu_REQ_reset`, `rfu_CB_reset`, `Wireless_SelectParentFromInput`).
5. The play check used only ordinary-play agreement; a function missing from functions.csv was
   assumed Thumb (`sub_0822F1B8` is ARM); decoding the ROM header as code gives spurious hits.
6. The terrain reader proof was partly by hand (435 `ScriptProc_Start` sites; `Terrain_LoadHP`
   using only the decompressed result).
7. Stale counts in docs/BUGS.md and the notes (D9 "962"/"965", D10 "58 more; 299"; the tool gave
   60 and 319), and two decoder skip hits on dead functions, not one (`Script_ReadVector32`,
   `Script_ReadVector16`).

What held: all 21 class changes between the two earlier counts are explained by the resource
rule; sample and terrain bounds are exact; all 1,198 decoder skips are jump tables; a fresh sample
of 50 D9 functions plus the 14 newly dead found no live reference; the three build-time checks
each fired on a planted error.

## What was verified and changed

1. `dead_code.checked_exclusions()` now filters every exclusion list wherever it is used
   (`resource_rules()`, `unreachable()`, `proven()`, so also a list built by hand): a span is
   excluded only if no aligned word anywhere in the ROM outside the kept spans, code literal pools
   included, equals its start or an address inside it; otherwise it stays ordinary data, repeated
   to a fixpoint. A pointer fact (symbols/pointers.txt, gen/pointers.txt) inside a span is a
   failure (there are none). I chose dropping over failing because 1,676 aligned words point into
   278 of the 927 spans today (mostly flag constants and data coincidences, 56 in the code region,
   none at a span start); failing would stop every build, dropping costs only those spans (2.35 MB
   of 3.6 MB). Tests: `test_tables.AuditTwoTests` plants the 08604B48 shape synthetically and the
   real 08604B48 exclusion on the ROM; both are dropped.
2. `check()` takes the decompressed blobs and fails a group whose member's address occurs in one.
   D12 fails that check and the narrower exclusion, so it is **demoted to a candidate**
   (`CANDIDATES`, printed, not counted). Missing for D12: a tool check that decompressed AE6C
   output is read only as grid bytes. docs/BUGS.md D12 says so.
3. Consistent rule for decompressed words: they stay roots for the dead proofs (conservative), but
   are no selecting path when classing live functions: a function whose only non-link path starts
   at such a word is classed by its other paths. `SaveMenu_UpdateSaveFailure` is now link.
4. The class is now `link: needs link hardware or a partner` (`reach.LINK`), with the docstring
   saying part of it runs with only an adapter attached and that the partner-bound share is not
   separated (the auditor estimated about two thirds). Not split: needs a hardware-only root set.
5. `dead_code.staged_audit()`: a function the ROM entered in a staged recipe (ledger
   `rom_agreement_kind` other than play/none; frontier and reach.py pass them) must be reachable
   once every script row counts as a root (staged recipes call commands directly, so D10 members
   are allowed). It passes. `guess_modes()` gives unlisted functions their mode from
   `arm_func_start` in gen/code.s, an ARM prologue or two `always`-condition words
   (`sub_0822F1B8` and the four IWRAM veneers come out ARM; mode_audit still uses functions.csv).
   `call_audit` skips the cartridge header inside the entry's body.
6. Tool check added: every `ScriptProc_Start` call passes a constant type in r0 (435 sites, via
   the new tracker, high registers included). Still by hand: that `Terrain_LoadHP` uses only the
   unpacked copy.
7. docs/BUGS.md: D9 957 (`SpreadShot_Create` and 956 more), D10 58 more functions and 300
   staged-only credits, D12 demoted, D13 added; the first audit note's skip-hit line corrected.

Counts (C functions without ROM agreement, 2,848): unreachable static 957, unused script command
58, proven 81, link 415, data-selected 754, code-reachable 583. Class changes against the count
before this branch: 13 data-selected to proven (D13), 5 proven to code-reachable (D12 demoted),
7 static to data-selected and 2 unused-command to data-selected and 2 static to link (the dropped
exclusion spans: `SlidingDoors_ClearSelection`, `SceneGrid_ComputeCellDelta`,
`PaletteFade_SetWaveParameter`, `TutorialOtenko_BeginAnimationPhaseEleven`,
`Anim_SetCurrentListHead`, the two `ScalarApproach_*`, `SceneActorRegistry_HaltPlacementFlaggedActors`,
`SceneNpc_SetSpecialModeFromScript`, `Serial_EnableReceiveInterrupt`, `Serial_OnReceiveInterrupt`),
1 data-selected to link (`SaveMenu_UpdateSaveFailure`).

Tests: `build/venv/bin/python -m unittest discover -s tools/portcov -p "test_*.py"` (68 pass).
