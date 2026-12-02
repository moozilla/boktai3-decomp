# Nidhoggr cannon conformance in scene 4906

Tags: #port #coverage #nidhoggr #verification

The [middle cannon recipe](../tools/portcov/recipes/nidhoggr-4906-middle-cannon.json)
continues checkpoint 0045 from a pinned bank battery into Pirate Island,
scene 4906, story 143. The clock and raw sensor are fixed. From Django's
starting point, walk Up+Right for 11 frames and Up+Left for 21 frames.
This faces the middle cannon at (3968, 256, 2688). Tap B once to strike it
with the equipped sword, then wait for the projectile to land.

| Zero-based poll | Outcome |
| --- | --- |
| 1745 | DeckCannon_InitProjectile (08199F34) initializes a horizontal shot. |
| 1776 | DeckCannon_OnProjectileCollision (08199F00) reports contact with a boss collider. |
| 1777 | Nidhoggr_ReceivePartContact (08193874) receives that defender, part index 7. Boss life still reads 6,609 at the input sample before the callback. |
| 1778 | The closing poll reads 6,318 boss life, a loss of 291. |

The [observer](../tools/portcov/conformance/nidhoggr-cannon.mjs) links the
projectile's collision callback to its initialized shot, then identifies
the attacked part from the defender collider relative to the Nidhoggr task.
This avoids comparing heap addresses between engines. The contact manager
copies the attacking collider for the recipient callback, so the two
callbacks are linked by the defender. The observer checks the original
ROM's captured registers against the port's hooks and compares actual
controller samples, scene and the boss HUD life field at every poll.

The controller runs store video frames and input polls separately.
The boot prefix includes video frames without a pad read. Use the recorded
input-poll masks for mGBA.

```sh
build/venv/bin/python tools/assets/saves.py bank --make
build/venv/bin/python port/build_game.py -j2
make -f tools/emu/Makefile build/emu/harness
node tools/portcov/conformance/nidhoggr-cannon.mjs \
  tools/portcov/recipes/nidhoggr-4906-middle-cannon.json build/lane7/nidhoggr-cannon
```
