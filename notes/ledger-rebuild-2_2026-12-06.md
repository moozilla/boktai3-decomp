# Ledger rebuild 2: staged actor outcomes, BIOS window, hang verdicts (2026-12-06)

Tags: #port #coverage #tooling #testbench

Branch `claude/wk-ledger3`, follows [ledger rebuild](ledger-rebuild_2026-12-06.md). All runs
`nice -n 10`, `-j4`. All figures measured.

## Figures

C progress inventory (11,810 functions); "agreed" is strict agreement with a reviewed outcome.

| Ledger | Recipes | Entered | Agreed | Ordinary | Staged | Symbol agreed / entered |
|---|---:|---:|---:|---:|---:|---:|
| Committed before this lane (d27568d663) | 947 | 8,148 | 7,606 | 7,248 | 358 | 7,474 / 8,006 |
| F: main 7fc9be974b as is (14daefbab0) | 918 | 8,311 | 7,899 | 7,365 | 534 | 7,765 / 8,168 |
| G: + wk-diff2, wk-stage3, BIOS window, task observer, no staged outcomes yet | 925 | 8,437 | 8,140 | 7,370 | 770 | 8,001 / 8,292 |
| I: + staged-task-v1 outcomes (b4baab5898) | 925 | 8,437 | 8,242 | 7,370 | 872 | 8,101 / 8,292 |

F to I: +343 agreed, +126 entered. G to I (the staged outcomes alone): +102 agreed. In I,
169 C progress functions have a `staged/*` scenario as their witness (82 from existence-only
scenarios, 75 from `destroyed`, 12 from `acts`).

`coverage/SUMMARY.md` has a new "Distance to done" table: of 11,810, 7,370 agreed in ordinary
play, 872 staged only, 195 entered without agreement, and not entered: needs real play 1,495,
never called 750, near a save 655, needs a peer or hardware 352, stageable 121.

## Staged actor scenarios: reviewed outcomes (staged-task-v1)

The `staged/KEY` scenarios match the ROM but had no reviewed closing observation. They now
carry one, built the same way for every scenario and checked on both engines:

| Piece | What it does |
|---|---|
| harness `covtask FIRST LAST ID POS WIDTH HP` | at every poll in [FIRST, LAST] walks the 14 task lists (0x03005280) and writes the task with this ID: present, list, flags, update, destroy, address, position (3 axes, s16 or s32 at POS), health (s16 at HP); 32 bytes to `staged-task.bin` |
| `measure.mjs` `monitor(..., {tasks})`, `watchTask(id, fields)` | the same projection on the port; the census of the poll before the block supplies that poll's row (the ID must be free there); `romProjection` compares the two series byte for byte, as for the other supplemental observers |
| `scenario.mjs` `s.watchTask(address, actor)` | after the spawn block, watches the created task; position and health offsets come from the typed view (decomp headers) when they lie in the task's block |
| `staged_outcomes.py` | writes `tools/testbench/staged_outcomes.json` from the ledger's runs whose task series the ROM reproduced: absent at the poll before the block, present one poll later with update and destroy callbacks (its type). `existence` when nothing changes after that (close one poll after the block); otherwise close at the last change of update callback, kill flag, position or health (`acts`, with `changed`), or when the task is gone (`destroyed`) |
| `staged_outcome.mjs`, `worker.mjs` | checks every sample on both engines (`outcome-failed` otherwise); the stage-omitted control (both engines, same task ID and fields) must fail the whole predicate, else `control: outcome also holds in the stage-omitted control`; on success `reviewed` gains `outcome:staged-task-v1` and `rom.close` the closing poll |
| `rebuild.py calculate` | credit stops at `rom.close`: an existence-only scenario credits the creator and what ran by the poll after the block, not the 600 idle polls and the attack after it |

### Results (rebuild I)

* 133 `staged/*` scenarios carry `outcome:staged-task-v1` and are credited (all with the
  stage-omitted control failing the predicate): existence 98, destroyed 25, acts 10
  (health 5, position 4, health and position 1). Position offsets were found for 30 tasks and
  health for 12; the rest have neither in their typed view, so only existence, state and
  removal can show.
* Not credited (39): 18 registry actors (not tasks: the `staged/*` registry actors need a
  projection-based outcome on their room-actor row, not done), 10 slot actors (pool entries,
  no task), 11 adopted tasks (the creator returns a task that existed before the block:
  0E37 4E69 5941 6273 B164 C0B0 CC28 D854 DFC6 FB8C, and 1745 whose census was refused), 3
  port-only link displays. 8 menu hangs.
* **Finding:** `staged/DB8D` (Sword) now differs: the task observer sees the Sword's position
  port [92, 732, 76] against ROM [94, 732, 73] at poll 1764; the portcov-v3 projection does not
  cover it. Not traced.
* No `update` callback changed in any watched task over its 600 idle polls and attack.
* Existence-only scenarios (credit only through the poll after the block): 0314 056E 0B50 0F87 12C4 1488 1909 1C82 2388 2687 286F 287D 28CB 2C8A 2FA5 34EA 382F 3D64 3D91 3DB0 3DF7 3F74 4383 472E 4759 4963 4D4D 4DDF 55C2 55E9 5734 5856 71BA 723E 7314 73FE 778B 794C 7BBC 7C62 80E2 8192 84CF 8ECD 8FCC 9053 9066 917F 9284 9519 9531 95F8 975E 98CB 9C24 9CC2 A8CB ACE3 AEB2 AF33 B06E B3D1 B4B4 B639 BCD2 C419 C438 C52A C60F C946 CBB0 CFD2 D3A9 D459 D53D D972 D9D3 DA0B DA0E DC21 E00D E043 E28B E435 E7BC E881 E9D3 EC71 EF66 F083 F156 F1F9 F3E4 F41A F426 F5EB F6D3 FEBB.

## BIOS open bus for null reads (6913, 1E93, CCD3, DFDC)

* Measured on the ROM (harness probes, `lifeless-town-reset-outcome` battery): in
  `AgbRFU_SoftReset` the `timerSelect` read through NULL gives 0x5E (timerL 0x04000278), the
  unused-I/O read returns 0x2811 (the next opcode) and the wait ends at once; `peek 0` and
  `peek 8` read E55EC002. The `claude/wk-diff2` note has the rest of the path (0xA0 after an
  SWI in `AgbRFU_checkID`, `sending` 0x02) and its UBFIX (`44a6952437`, NULL `gSTWIStatus`
  selects timer 0), merged here.
* `port/game/game.c`: the after-interrupt word E55EC002 is written over addresses 00-3F at
  every interrupt return (`invoke`), so null stores there are dropped by the next interrupt.
  The after-SWI word E3A02004 is not modelled: the SDK calls are port functions with no
  common entry. Soft-reset code in game.c is untouched.
* Verified before the rebuild (`rebuild.py --only`): 6913, 1E93, CCD3, DFDC, 2687 match the
  ROM; `soft-reset-after-game-over`, `pilot-vanargand-head-chase-quit`,
  `lifeless-town-reset-outcome`, `checkpoint/lifeless-town-reset`, `lane9-eeprom-reload`,
  `lane9-link-unlock-fresh-save`, `wireless-startup-and-exit`, `sound-test-menu` pass with a
  ROM match; `soft_reset_null_page.mjs` (AgbMain 2 entries, 386 polls after the reset) and
  `soft_reset_host_call.mjs` (687 polls after) pass.

## Open items from the previous owner

* **Menu hangs.** The eight menu creators (0BFE 3A31 5CBB 648F 96CD A67B B0BC F86E, actor
  and staged) loop forever inside one frame (Script_ExecuteBlock on an opcode with no case;
  the ROM does the same). The worker now sends a heartbeat every 60 frames over IPC; the
  runner calls a run that reports no frame for 20 s a hang, with `stallFrame` the last
  reported frame (deterministic for the same inputs: the loop starts in the same frame), and
  the ledger caches it. Before: 16 x 65 s (1,042 s CPU in rebuild F) on every rebuild; after:
  about 20 s each once, then cached. A pure in-frame loop has no deterministic poll budget on
  the port (no instruction counter), hence the wall threshold with a margin of about 1,000x a
  frame.
* **t77.** 732,877 polls; 222 s warm with the ROM cached (rebuild F), 809 s cold. Its reuse
  record lists 2,598 source units; a change to any of them reruns it, so it is never reused
  across a port change that touches a common unit. Inherent to unit-level reuse; finer reuse
  would need per-function code digests in the trace manifest.
* **example/script-and-c.** The C snippet declared a 160 MiB memory maximum while the game
  now imports 4 GiB (LinkError). `snippet.py` links with a 4 GiB maximum; its `--path` also
  recomputed the cache key without the link flags and printed the stale module. Passes now.
* **pilot test.** 0x08029FF8 has three names in the port's code table (ELF label,
  functions.csv `NidhoggrDuel_UpdateIdle`, the PROGRESS.json subsystem alias
  `GridActor_IdleState`); `name()` reports the last listed. `build_game.code_addresses` now
  lists the functions.csv name last.
* Control verdicts are keyed on `movie_outcome.mjs` and `scene_observers.mjs` too (the
  staged lane saw a stale verdict after an observer change).

## Timings

| Run | Change | Wall | User CPU |
|---|---|---:|---:|
| F | port changed since ledger2's cache, ROM cache warm | 24:52 | 5,886 s |
| G | harness changed (cold ROM), port changed | 35:44 | 8,958 s |
| H | measure.mjs changed, ROM cache warm | 19:42 | 5,119 s |
| I | staged outcomes only (scenarios rerun) | 4:27 | 1,108 s |

Hang recipes: 16 x 65 s in F, 21-22 s each in H, cached in I.

## Next

1. Registry-actor outcomes (18): close on the projection's room-actor row (type, ID, HP,
   position) the block adds; `validateActorOutcome` needs a close before the last poll, like
   `rom.close`.
2. Trace the Sword position difference (`staged/DB8D`, poll 1764).
3. Adopted tasks (11): watch the task the block changes rather than creates, or restage.
4. The 8 menu hangs still need valid staging (the ROM hangs too).
