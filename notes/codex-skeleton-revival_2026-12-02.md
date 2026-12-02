# Skeleton defeat and revival in Lifeless Town

Tags: #port #coverage #skeleton #verification

The [controller movie](../tools/portcov/recipes/skeleton-3232-revival.json)
continues checkpoint 0013 in scene 3238 and advances the Count's
pre-fight dialogue. It takes the rear door into scene 3232. A straight
approach and seven spaced B presses defeat one of the room's two
Skeletons. The movie waits in that room through the revival.

| Input poll | Observed outcome |
| ---: | --- |
| 3478 | The damaged Skeleton enters defeat pose 10. |
| 3517–3518 | Its health becomes 1, and it enters hidden pose 17. |
| 4119 | Hidden timer 601 triggers the mode-1 actor reset. |
| 4217 | The same Skeleton begins rise pose 13. |
| 4273–4274 | The actor regains 190 HP. |

The [observer](../tools/portcov/conformance/skeleton-revival.mjs) checks
each hidden timeout update, the three animation selections and the two
health writes. It probes the ROM health stores immediately before the
instructions at `080BD7CE` and `080BBA7C`, and compares the matching
port callbacks on the same actor. Omitting the final B press fails the
expected revival sequence. At checkpoint 0003, the earlier level-up
lesson had already cleared the tested Skeleton route.

Run `node tools/portcov/conformance/verify.mjs '^skeleton-3232-'`.
