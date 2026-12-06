# Ledger integrity: reviewed outcomes are now required for credit

Tags: #port #coverage #tooling

The port coverage ledger (`tools/portcov/`) now credits a function with ROM agreement only when
its strict `portcov-v3` interval also ends in a **reviewed closing observation** that both engines
satisfy at the final input poll, and both engines start from the same battery bytes. Equality of
the projection alone no longer earns credit. This closes the two false credits in
[the verifier review](portcov-verifier-review_2026-12-02.md).

## Before and after (C progress inventory, 11,810 functions)

| Measure | Main before (PR 1110) | This branch | Change |
|---|---:|---:|---:|
| Entered on the port | 68.31% (8,068) | 68.61% (8,103) | +35 |
| Strict agreement, total | 66.15% (7,812) | **58.04% (6,855)** | −992, +35 |
| Strict agreement in ordinary play | 3,735 (shortest-witness attribution) | 6,645 | see below |
| Additional, staged on both | 4,077 | 210 | |
| Equality alone (the old rule) on the same replays | — | 66.44% (7,847) | |
| Recipes replayed | 679 | 686 | |
| Runner errors | 43 | 0 | |

The ordinary/staged rows are not comparable across the two columns: the old split took the kind of
the single shortest witness, so a short staged recipe hid ordinary witnesses of the same function.
The ordinary and staged unions are now computed independently and an ordinary witness is kept over
a shorter staged one, as the review asked.

**Lost credit: 992 functions**, all because no reviewed outcome closes the interval. By category:
Menus, HUD and dialogue 272, Link and wireless 165, Effects and presentation 146, Scene actors and
NPCs 140, Field objects and hazards 117, Monsters 62, Player 25, Bosses 22, Engine core 20,
Libraries 11, Hardware, time and save 10, Minigames 2. The 275 uncredited strict intervals are:

| Recipes without a reviewed outcome | Count |
|---|---:|
| `auto/` movies, ordinary play | 79 |
| `auto/` movies, staged on both (50 have commands but no `stageWitness`) | 86 |
| `bank/` smoke movies | 83 |
| `checkpoint/` movies | 13 |
| testbench `menu/`, `actor/`, `example/` | 14 |

**Gained credit: 35 functions**, all witnessed by the 43 scene-fixture recipes that were runner
errors before (top: `ratatosk-defeat` 9, `solar-bank-deposit` 7, `pilot-pirate-pile-driver-shadow`
6, `dual-armor-charge-exchange` 5).

206 strict intervals earn credit: 85 movie `outcome` (42 named checks, 24 scene observers, 19
`portcov-v3` actor outcomes), 47 `expectedOutcome`, 47 `stageWitness`, 27 targeted `*V1` observers.
Every recipe of the last four kinds that reached a strict interval is credited.

The seven ROM differences are unchanged: six `pilot-hresvelgr-*` at poll 4,747 (Hresvelgr z 3297 on
the port, 3298 on the ROM) and the historical `t77-implicit-intro-control` at poll 1,632.

## What changed

1. **Controls** (`tools/portcov/tests/`). `edited_battery.py` now passes: b26's two-poll prefix is
   labeled staged (edited `solarBaseline` header) and pairs 328 C addresses by equality, but earns
   0 credit (`no reviewed outcome`). `otenko_outcome.py` reproduces that the projection cannot see
   the omitted procedure 1482 (the omitted ROM run still matches all 1,314 staged port
   observations), and now asserts the ledger credits none of its 578 paired bodies. Both run
   against the built ledger tree as in the review.
2. **t77 fix.** The four lane9 recipes that used `save: null` now load the pinned erased 8 KiB
   EEPROM (`7d2c7ac4…`), as t77 already did. A null save is classified as an `implicit` battery
   and earns no credit; only `t77-implicit-intro-control` keeps it, as the historical baseline.
3. **Fields the ledger ignored.** cov4 `expectedOutcome` (with `actors`) and `outcome` with observer
   `portcov-v3` are checked in each engine's projection stream after the match. Scene observers
   (`solar-bank-v1` and 22 others) share their layouts with `verify-scene-outcome.mjs` through
   `scene_observers.mjs` and go through the movie outcome tick dump on both engines. cov7 `*V1`
   recipes run their targeted observer after the replay; a failure withholds credit and is listed.
4. **SUMMARY.md** opens with the evidence-by-kind table (ordinary / additional staged / port only /
   all entered) with the signed change against the committed ledger (`--compare REV`), the
   equality-alone figure, and an "Uncredited strict intervals" section; each recipe row says why
   it is or is not credited.

## Rebuild time

| Rebuild | Time |
|---|---:|
| Cold, 686 recipes, `-j2 nice -n 15` (owner's hours) | 61 min |
| Fully cached | 9 s, ledger byte-identical |
| Port changed, ROM runs reused (`romcache.mjs`), simulated by changing `NODE_OPTIONS` | 14.1 min, ledger byte-identical |

The ROM half of each replay (traced mGBA) is about 80% of its time and does not depend on the
port binary except through the port's observation stream, which the harness compares online.
`romcache.mjs` keys each ROM run by the ROM, harness, mGBA library, script, battery and expected
observations, so a port rebuild that leaves a recipe's observations unchanged replays only the
port side. `--fresh` records without reusing. Raw 8 MiB execution maps are deleted once a replay
is cached (686 of them would have used about 6 GiB). The ROM cache holds compressed records
under `build/portcov/romcache/`.

The port-changed rebuild is 4.3 times faster, not the 100 times aimed for. Its long pole is the
port side of `auto/t77` (732,906 frames in one process); no mGBA process ran during it. Next
step for speed: run t77's port replay alone at the start of the queue (it already sorts first)
and give the remaining recipes the other workers, or checkpoint the port's state at the t77
poll boundaries that other recipes share.

## Next

* The 992 lost functions return with reviewed outcomes. Cheapest first: the 83 `bank/` smoke
  movies and 13 `checkpoint/` movies need one closing `expectedOutcome` each (scene, story,
  player life at the final poll, plus the actor list where it shows the interaction); the 50
  staged recipes with commands need a `stageWitness`.
* Trace the Hresvelgr z split at poll 4,747.
