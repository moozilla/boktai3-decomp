# Vanargand sweep conformance in scene 6165

Tags: #port #coverage #vanargand #verification

The [sweep recipe](../tools/portcov/recipes/vanargand-6165-sweeping-projectile.json)
continues checkpoint 0070 directly into scene 6165, story 187. The
route uses the pinned battery, fixed RTC and sensor, a 60-frame
Up+Right move and neutral input. The earlier 6554 start from
checkpoint 0001 played the dream dialogue, so the witness uses the
native 6165 arena.

| Zero-based input poll | Observed event |
| --- | --- |
| 1987 | Vanargand enters Vanargand_UpdateSweepingProjectileAttack (081AA788). |
| 2083 | The attack calls VanargandProjectile_CreateWithSource (081B71D4) for one of the actor's halves, claiming projectile slot 0. |
| 2146 | PlayerContact_ApplyResponse (0815E1F0) receives the projectile's attack collider. Django has 384 HP. |
| 2148 | Django's HP drops to 349. |
| 2149 | The arena and 349 HP persist at the closing observation. |

The [observer](../tools/portcov/conformance/vanargand-sweep.mjs) records
the sweeping actor, source-linked spawn and allocated slot. On the
ROM it checks the spawn's return address and reads the slot at the
instruction after 081B6810 returns. The port uses the call and exit
hooks. Each engine must link its own projectile collider to Django's
body collider and report the same sequence. The observer also checks
actual sampled inputs, scene and Django's life at every poll.

```sh
build/venv/bin/python tools/assets/saves.py bank --make
build/venv/bin/python port/build_game.py -j2
make -f tools/emu/Makefile build/emu/harness
node tools/portcov/conformance/vanargand-sweep.mjs \
  tools/portcov/recipes/vanargand-6165-sweeping-projectile.json build/lane7/vanargand-sweep
```
