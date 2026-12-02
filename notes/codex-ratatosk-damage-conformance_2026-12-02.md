# Ratatosk sword contact conformance in scene 5965

Tags: #port #coverage #ratatosk #verification

The [sword contact recipe](../tools/portcov/recipes/ratatosk-5965-sword-contact.json)
continues checkpoint 0065 into Dark Castle, scene 5965, story 170. Django
approaches with Up+Right for 45 frames and Up+Left for 22 frames, then
presses B three times at intervals of 21 input polls. Both engines use the
same pinned bank battery, clock, solar sensor and controller inputs.

| Zero-based input poll | Observed outcome |
| --- | --- |
| 1655 | The boss has 4,040 HP at the first B press. |
| 1659–1667 | The first attack makes contact. HP stays at 4,040. |
| 1680–1688 | The second attack makes contact. HP stays at 4,040. |
| 1701 | The third attack makes contact. |
| 1703 | Ratatosk's defeat check reads 3,921 HP, a loss of 119. |
| 1704 | The closing input poll still shows the arena. |

The [observer](../tools/portcov/conformance/ratatosk-damage.mjs) pairs
Ratatosk_OnDamageCollision at 081F9BEC with the native signed health read
in Ratatosk_ProcessDefeatState at 081F7A02. The source port reads the same
field at entry to that routine. Each engine must report one Ratatosk
identity through every observed contact and health sample. The damage
callback must name the boss's own hurt collider. The comparison establishes
when life changes while Django uses the same sword and stays in place.
Replacing the third B press with a neutral sample failed the contact check.

```sh
build/venv/bin/python tools/assets/saves.py bank --make
build/venv/bin/python port/build_game.py -j2
make -f tools/emu/Makefile build/emu/harness
node tools/portcov/conformance/ratatosk-damage.mjs \
  tools/portcov/recipes/ratatosk-5965-sword-contact.json build/lane7/ratatosk-damage
```
