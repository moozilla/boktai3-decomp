# The native Axe encounter in Dark Castle

Tags: #port #coverage #axe #dark-castle #verification #080F7580 #080F75C0 #080F79A8

The [ordinary controller movie](../tools/portcov/recipes/axe-3998-sword-and-orbit.json)
starts on checkpoint 0029 before the Axe completion bit is set. It takes
three detours with the clock and sensor held at declared values.

1. Get the Bomber frame in 3923 and use Luna to open Trinity's wall.
2. Advance the native dialogue in 3967, take the east door in 3972,
   and defeat the Vorn and Ice Dog in 3984. Collect the Frost lens from
   flag 82 and equip it on frame 0 on the way back.
3. In 3938, take the west passage around the lava to 3949. Push the
   first ice block past the shutter's switch, push the second north, and
   then push it west against the first block. In 3955, shoot the fireball
   with Frost and step on 4D9D. The native platform sequence advances
   story to 101. Return to 3972 and cross the platform to 3992, which
   leads into the Axe encounter at 3998.

| Poll | Matched observation |
| ---: | --- |
| 31789 | The scene initializes Axe. |
| 32490–32491 | The first sword contact reaches Axe's body colliders. The HUD reports 834 of 900 HP one poll later. |
| 32502–32886 | Five Axe attacks reach Django. His life falls from 111 to 44. |
| 33165–33620 | Axe updates the orbit attack 85 times, with a pause while Django uses a healing item. |
| 33619–33627 | Three orbit colliders latch contact across nine polls. |
| 33808–33810 | A sixth counterattack leaves Django at 113 HP. |
| 33916–33977 | Axe's life drops from 42 to -24, and all 62 defeat updates run. |
| 34038 | The arena sets its completion bit. |

The [observer](../tools/portcov/conformance/axe-encounter.mjs) connects the
body and orbit colliders, orbit and defeat phases, and all 14 health
updates to the initialized Axe. It links its hits to Django's contact
response through the attacking collider. It compares controller polls,
positions, life, story, and the completion bit through poll 34039.

Releasing B at video frames 32502 and 32503 delays the first body
contact to poll 32664 on both engines. The orbit, latch, and defeat
never occur by the same cutoff, so the expected outcome fails.

Run `node tools/portcov/conformance/verify.mjs '^axe-3998-'`.
