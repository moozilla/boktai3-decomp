# San Miguel warehouse equipped-slot guard

Tags: #port #coverage #storage #inventory #verification

The [controller movie](../tools/portcov/recipes/storage-2538-equipped-guard.json)
continues checkpoint 0066 and selects the San Miguel warehouse from
hub 0. It talks to the attendant in scene 2537 and opens the native
warehouse in scene 2538. Two R presses choose equipment. The first
deposit targets assigned equipment slot 1. The second targets
unassigned equipment slot 0.

| Input poll | Observed outcome |
| ---: | --- |
| 2060 | The availability check finds slot 1 assigned and the deposit stays in selection without an inventory write. |
| 2164 | Slots 0 and 16 pass the guard and start the deposit animation. |
| 2176–2177 | The animation transfers ID 3 at condition 1000 into storage slot 16. Slot 0 becomes empty. |

The [observer](../tools/portcov/conformance/storage-equipment.mjs)
reads both availability return sites in ROM and the matching port
callback. It checks the one animation and the one completed swap, and
samples the three equipment entries and assignment on every poll.
Equipped ID 26 remains assigned to slot 1 at condition 840. Omitting
Right before the first deposit chooses the unassigned sword first
and fails the expected guard sequence.

Run `node tools/portcov/conformance/verify.mjs '^storage-2538-'`.
