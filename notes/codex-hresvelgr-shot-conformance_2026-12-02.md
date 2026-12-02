# Hresvelgr shot conformance in scene 3588

Tags: #port #coverage #hresvelgr #verification

The [shot contact recipe](../tools/portcov/recipes/hresvelgr-3588-shot-contact.json)
continues checkpoint 0023 into the Ancient Tree arena, scene 3588, story 82.
The battery leaves Hresvelgr alive. The movie advances the five-page
scene dialogue with spaced A presses, waits for the fight to resume, then
moves Up+Left into a shot. It uses the pinned battery and fixed RTC
and sensor settings.

| Zero-based input poll | Observed event |
| --- | --- |
| 3198 | Shot slot 6 hits Django, runs Hresvelgr_OnShotCollision (081A349C), and releases the slot through 081A3380. PlayerContact_ApplyResponse (0815E1F0) receives the same collider pair. |
| 3199 | Django still has 145 HP. |
| 3200 | Django's HP drops to 125. Hresvelgr still has 1,019 HP. |
| 3201 | Both HP readings persist at the closing observation. |

The [observer](../tools/portcov/conformance/hresvelgr-shot.mjs) identifies
each shot by the order in which its collider was initialized at 081A34B4.
It verifies that the released shot owned the collider from the collision,
and that Django's contact response used that attack and defender. Port
hooks and ROM probes supply the callbacks independently. The replay
samples the same two health fields and actual pad bits at every input poll.

```sh
build/venv/bin/python tools/assets/saves.py bank --make
build/venv/bin/python port/build_game.py -j2
make -f tools/emu/Makefile build/emu/harness
node tools/portcov/conformance/hresvelgr-shot.mjs \
  tools/portcov/recipes/hresvelgr-3588-shot-contact.json build/lane7/hresvelgr-shot
```
