# Pilot coverage recipes

Tags: #port #coverage #play

For each `pilot-*.json` in `tools/portcov/recipes/`, the matching segment under
`tools/pilot/segments/` produces the pad movie, play score and captioned MP4.
The ledger recipe expands to the full controller stream from boot. It specifies
an input-poll schedule, a fixed RTC, and the raw sensor settings. The bank
checkpoint refers to the translation bank converted by `tools/assets/saves.py
bank --make`. `solarBaseline: 230` changes the uninitialized sensor header to
the game default on the copy loaded by both engines. The recipe's SHA-256 is
for that exact battery. The raw bank input is pinned in `tools/portcov/bank.json`.
No game state was staged.

## White Forest fireball

`pilot-white-forest-fireball.json` starts from bank 0029, entering White
Forest scene 3865 at story 95. The selected take acquired the Frost Lens in
3984 before returning to 3955. One Frost shot reduced the variant-1 hazard
from 20 HP to zero. Django then stepped onto switch 4D9D and exited to 3960.
The scene 3955 encounter used one attack, which connected, with zero life lost,
zero healing and zero attack-volume exposure over 408 frames. The full return
window began in 3984 at poll 16680 and lost 11 life along the way.

The coverage recipe includes 40 neutral frames after the movie reaches 3960
so the exit is witnessed with the player present. In the final zero-based
poll 20741, both engines report scene 3960, story 99, saved and active life
133, position (1508, 256, 996), no held keys, and all three presence bits.
The complete projection agreed over all 20,742 input polls. The native
fireball HP and lens inventory were checked by the pilot replay separately.
The clip is `build/pilot/video/white-forest-fireball.mp4` at normal speed.
This take predates the lane 6 prospective first-attempt rules.

## White Forest side door

`pilot-white-forest-side-door.json` starts from bank 0032 at scene 4217,
story 110. It returns through CD22 to scene 4192. The first attempt in this
room used a turn onto the flat shelf, then CD24. The locked 540-poll
objective was to arrive in scene 4205 with the bank equipment, sword 10
and lens 3, without attacks or items. It succeeded in 185 measured polls
with zero damage, attacks, healing or attack-area exposure. A direct walk
toward the door stayed against the initial shelf wall for all 540 polls.
The earlier eligible-door search in bank 0031 ended without a route or
combat when the player stayed under scripted movement lock.

The measured start is zero-based poll 1827. At closing poll 2017 both
engines show scene 4205, story 110, life 231/280, player position
(2182, 256, 1408), no held keys, and all three presence bits. The full
20-second-plus boot prefix is in the 2,018-poll recipe alongside the
normal-speed first-attempt clip at `build/pilot/video/white-forest-side-door.mp4`.
