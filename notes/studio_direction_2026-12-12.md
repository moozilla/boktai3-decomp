# From a mark on the screen to a dodge the player can repeat

Tags: #studio #port #vanargand #player #contact #gcl #081B28D8 #081B5D8C #081AFB94 #0815E1F0 #0815E8A4

A player points at a spot under Vanargand's hand. Can an agent make that
the starting position without costing them life before Studio hands over
control? There are two separate questions. Does the coordinate mean the
same thing in the running game and the entrance script? Will the enemy
give the player a chance to get out of the way?

## Ask with a gesture

Use [Play and edit](../tools/studio/play/README.md#point-at-what-you-mean)
with the local checkpoint `0070.sav`. At the scene 6165 arrival, frame
1705 in the port, pair a client and drag on the **Point it out** layer
from pixel (159,121) to (74,93). Mark the boss at (157,54). Pixels below
are native screen coordinates, regardless of the displayed zoom.

`studio_direction` resolves the first mark to `Player_Update` and the
second to `Vanargand_Update`. It passes the displacement through the same
preview used by a real drag. Projecting the difference at height 256 gives
a position of (677,256,1584). Sending its guarded `changes` to
`studio_edit` and taking two steps with no buttons put the player there.
The original reference was refused after a restore. The marked screenshot
is a separate layer. A read or preview left the normal screenshot unchanged.

## Find out who else uses the entrance

Repeat the gesture on the restored scene. Send the first mark's
`entrancePreview` to `studio_place_player`. On this save the chain is
6165 → 6161 → 914 → 928 → 904. The placement is in script 6161, line 5.

```diff
-  @enter_at_position(x: 1280, z: 1280, facing: 0, entrance: 47);
+  @enter_at_position(x: 677, z: 1584, facing: 0, entrance: 47);
```

Both 6160 and 6165 use that procedure. A change here also affects the
matching call from 6160. These play checks cover only the 6165 start.
Applying the preview by omitting `preview` gives a verified spawn at
the requested position. But after the room has been running, the player
is at (677,256,2017) with 384 life instead of 460. The port and mGBA
agree on all 1,689 sampled reads and the final picture.

## Why the player moved

On this replay the player task is at 0200A374. A probe on
`PlayerContact_ApplyResponse` (0815E1F0) gives the incoming collider
0200E1E0 in r1 and the player's 0200A5A4 in r2. The first has callback
081AFABD (Thumb) and belongs to the paired half at 0200E12C. The
[initialization](../src/bosses/vanargand/VanargandCombat_InitializeCollider.c)
sets half-extents (112,256,112). The player contributes (50,127,50).
Compare the absolute center distances against their sums. The
[axis test](../src/scene/collision/collider.c) counts equality as contact.

At read 1620 their centers were (595,647,1423) and (677,383,1584).
The differences (82,264,161) are within (162,383,162). A watch on
`0200A798:20` caught the store of 76 to `pendingDamage` at 0815E626
in mGBA frame 1837. The next frame stored 384 to `life` at 0815EB12.
By read 1621 the player's Z had already moved from 1584 to 1712.
The [player fields](player-vitals_2026-12-12.md) let us distinguish
the attack from the later subtraction and the end of the knockback.

I moved the starting point another 128 units along Z to (677,256,1712).
This time the player had 460 life at the handoff and was still at the
intended spot. An idle player still gets hit on the next strike.

## Predict a dodge from the C

The half's `requestedState` is 8. The [callback table and ground
strike](../src/bosses/vanargand/vanargand_parts.c) show that case 2
samples the player's position once on entry. After twenty updates the
motion follows that saved target. Walking right moves X by 8 and Z by
−8 per input in this state. Twenty moves give 160 units along each
axis. Contact is still possible out to 162. A twenty-first move gives
168. This prediction only applies to the measured strike, start and
direction. An earlier release may be safe with a different aim.

Play from the new arrival. Wait 22 inputs. Hold Right for 20 inputs.
Wait 48. Then choose **Replay my inputs**, select **After 1731 · Release
RIGHT** and choose **Later**. For a paired client use `studio_take`,
then `studio_try_take` with the returned id, `at: 1731` and `offset: 1`.
The input counts here include Continue. In a project that records from
arrival the same boundary is at 42, usable with `studio_retime`.

| Reading | Right for 20 | Right for 21 |
| --- | --- | --- |
| Target X,Z sampled at read 1712 | 677,1712 | 677,1712 |
| Player X,Z at read 1738 | 837,1552 | 845,1544 |
| Hand X,Z at read 1738 | 675,1706 | 675,1706 |
| X distance at that read | 162, touching | 170, clear |
| Life at read 1739 | 384 | 460 |
| Last X,Z after waiting | 1332,1552 | 845,1544 |
| Reads checked in mGBA | 1,779 | 1,780 |

For the shorter hold the two stores occurred in mGBA frames 1956
and 1957. Neither occurred for the longer hold through this observation.
The two port replays each agreed with mGBA at every sampled input
and on all final pixels. Returning restored the first attempt. Taking
control after read 1711 and playing the 21 inputs manually through the
step command produced the same picture and life.

For a local instrumented check, use the commands from
[compare.py](../tools/studio/play/compare.py). Add `watch 0200A798:20`
and `probe response 0815E1F0` before the holds. On this save append
`0200E1E0:54,0200A5A4:54,0200E288:18,0200E1D0:6,0200E1BC+0:6`
to the tick dump regions. Read the two colliders' signed halfwords
at +1C (half-extents) and +24 (centers). The last two regions are
the relative target and the origin. Resolve the owner and pointers
again for other saves. Read numbers above are one-based.

An in-place export of script 6161 alone changes two halfwords at ROM
offsets E54713 and E54716. Its 22-byte IPS has SHA-256
`40a4f106ab04d0667db5e2a8db1aa4fc556a12698f3262398e2c941e21db6615`.
The standard linked IPS is 208 bytes. Both use the same entrance values.
For this start the two patches agreed through 1,779 reads with no buttons
after Continue. The in-place version also produced both outcomes above.
