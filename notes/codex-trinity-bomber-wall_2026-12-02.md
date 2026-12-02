# Trinity's Bomber wall

Tags: #port #coverage #dark-castle #verification #080515C0

The [ordinary controller movie](../tools/portcov/recipes/trinity-3931-bomber-wall.json)
starts on Dark Castle checkpoint 0029. It detours from 3874 through 3905,
3911, and 3917 to obtain the Bomber frame in 3923. Once the frame is held,
Django returns the way he came and meets Trinity in 3931. The pause menu
pairs Bomber with Luna, which fires with the energy bar empty.

| Poll | Matched observation |
| ---: | --- |
| 10514 | Scene 3931 creates quest barrier E912. |
| 14150 | The grenade explosion contacts the barrier. |
| 14151 | The same wall emits break particles, then receives one more contact from the same explosion. |
| 14152 | The wall's task destroys its sprite, collider, and terrain registration. |
| 14986 | Trinity's scene advances story from 97 to 98. |
| 15398 | Django takes the door to scene 3938 with 148 HP. |

The [observer](../tools/portcov/conformance/trinity-wall.mjs) links the
blast contacts and cleanup to one wall on each engine. It compares
controller polls, scene, story, and Django's position and life through
poll 15492. The movie reaches 3938 from the unedited battery with a fixed
sensor and the declared clock. Removing the extra B press preserved the
full outcome. Omitting the remaining B press produces no wall contact
and fails the observer. Run `node tools/portcov/conformance/verify.mjs '^trinity-3931-'`.
