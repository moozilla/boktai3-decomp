# Source port coverage baseline

Tags: #port #coverage #tooling #scripts #actors

[The coverage ledger](../coverage/SUMMARY.md) measures entries in the source
port. [The frontier](../coverage/FRONTIER.md) ranks the remaining paths by
candidate functions per recipe. The inventory includes all addresses in
`symbols/functions.csv` and the additional addresses in `PROGRESS.json`.
The report presents both denominators. Staged scenarios contribute from boot
through their final frame or failure.

| Inventory | Entered on the port | Entered with ROM agreement |
|---|---:|---:|
| Function symbols | 59.35% (6,756 / 11,384) | 41.33% (4,705 / 11,384) |
| C progress | 57.98% (6,847 / 11,810) | 40.25% (4,753 / 11,810) |

The measurement replays 12 archived Autopilot movies, 13 committed checkpoint
movies, 83 bank smoke runs, 206 catalog and menu scenarios, and six examples.
Each archived movie stores input runs, skipped poll frames and solar changes.
Its battery is reproduced from a bank save with the original solar-baseline
adjustment where applicable. The recipe records the battery digest.

On the C progress inventory, the checkpoint and bank replays add 3.81
percentage points over the testbench entry count. The archived movies add a
further 14.06 points. The same additions raise the ROM-agreeing union by
14.05 and 15.20 points, respectively. All 320 cases completed on the port.
The ROM comparison found 121 complete matches and one difference. The
remaining 198 cases use port-only setup or actions.

## Original ROM agreement

The comparison checks scene, story, saved life, player position and controller
bits at every input poll. Credit ends at the first disagreement. The old
Autopilot end-state and ROM trace reported a different measurement.

The continuous `auto/t77` movie executes through all 732,906 port frames
and enters 5,131 inventory functions. At input poll 1,632 in scene 1470,
the sampled story was -1 on the port and 0 on the ROM. The result credits the
agreeing prefix through poll 1,631. The `auto/b44` movie matches through
poll 212,210.

The short `--through-tick 1632` diagnostic reproduces the difference in 1.9
seconds of replay. A probe through frame 1,750 shows the story values converge
at poll 1,719. Before the split, the port reads battery blocks 17 and 146 into
the active script variable bank at frames 1,641 and 1,644. The port initializes
its empty battery to `FF` bytes. Two scratch comparisons supplied the same
explicit 8 KiB battery to both executors. The all-`FF` and all-zero batteries
each matched through poll 1,733. This isolates the observed intro difference
to the executors' implicit battery setup. Qualifying the later entries requires
a committed explicit battery recipe and a replay beyond the sampled prefix.

The bank supplies the same battery to both executors. The testbench's staged
actor injection, forced damage and raw state mutations get port-entry credit.
The input-only cases, including the native Floor Switch scene fixture, get ROM
credit through their sampled cutoff.

## Fixes and verification

The worktree's older ELF had the original addresses under earlier names.
Seeding the port's code map with the current symbol names made callback lookup
work again. The Ghoul equipment fixture and Collection Book fixture had stale
field or callback names. The synthetic Floor Switch fixture timed out on the
first update. Its replacement continues into Ancient Tree scene 3431, entrance
7, story 85. The scene script supplies the switch's terrain-selected sprite and
callbacks. The replacement matches through poll 2,296. This change updates
the AB8E row in the checked-in catalog. The full catalog regeneration check
already differed from the checked-in catalog before this change.

The automated checks cover per-recipe hashes and agreement cutoffs, static
caller and scene paths, LLVM block-site placement and the existing testbench
and Autopilot cases. The independent Sealed Prison checkpoint verifier reports
MATCH.

Block coverage uses the wasm build with one byte per pre-optimization LLVM IR
block. In three paired runs of the 38,426-frame `b26` movie, both builds
entered 2,444 functions and sampled 38,407 polls. Regular wasm took
11.2–11.8 seconds, and the block build took 11.1–12.8 seconds. The block
module adds about 1.4 MiB and compiled its additional objects in 50 seconds.
The suite left 322 entered functions below half of their measured blocks.
The first sweep took 12 minutes 51 seconds with four workers. Replaying
the testbench after the Floor Switch fix took 69 seconds with all movies
cached. The completely cached rebuild took 6.5 seconds.

Run and extend the ledger using [the tool README](../tools/portcov/README.md).
