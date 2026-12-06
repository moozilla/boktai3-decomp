# Ledger rebuild 2: staged actor outcomes, BIOS window, hang verdicts (2026-12-06)

Tags: #port #coverage #tooling #testbench

Branch `claude/wk-ledger3`, follows [ledger rebuild](ledger-rebuild_2026-12-06.md). All runs
`nice -n 10`, `-j4`. All figures measured.

FIGURES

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

STAGED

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

TIMINGS

## Next
