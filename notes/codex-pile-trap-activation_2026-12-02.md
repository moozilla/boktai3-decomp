# Pirate Island Pile Trap activation

Tags: #port #coverage #player #piletrap #verification

The [controller movie](../tools/portcov/recipes/pile-trap-4572-solar-pile.json)
continues checkpoint 0039 in scene 4572. Three Select+L quick changes
switch to the learned Pile Trap action. L places the trap at Django's
current position. Holding A releases the Solar Pile, and releasing A
returns the same marker to recovery.

| Input poll | Observed outcome |
| ---: | --- |
| 1938 | Placement motion starts. The shared resource check for slot 3 returns 0. |
| 1958 | Placement succeeds and changes the marker from hidden to placed. |
| 2030–2031 | A starts Solar Pile, the marker becomes active, and duration drops from 960 to 959. |
| 2116–2118 | The marker enters recovery and the remaining duration stays at 874. |

The [observer](../tools/portcov/conformance/pile-trap.mjs) links the
placement and activation handlers to the same marker, compares every
marker update in the interval, and checks the action state and duration
on both engines. It reads the ROM's placement and activation return
values at their Thumb return instructions. Omitting A leaves the trap
without a Solar Pile activation and rejects the replay.

Run `node tools/portcov/conformance/verify.mjs '^pile-trap-4572-'`.
