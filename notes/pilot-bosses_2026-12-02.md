# Sabata's repeated sun lure and Nidhoggr's defeat

Tags: #port #coverage #nidhoggr #sabata #play

The Sabata extension from bank 0033 uses the central column to draw five
more approaches through sunlight. Django gives the pursuit spin room
and backs out before the ground attack reaches him. The pursuit can stall
when Django stays in the light, so step south to renew it after Sabata
retreats. All six passes cost Sabata 300 HP and Django stays at 280/280.
Earlier trials rushing the
spin lost 80 life. One charged Bomber shot made contact and displaced
Sabata during his repeated shot, with no loss to his HP. The extended
sunlight take covers the opening and leaves the later phases unresolved.

At the end of that take, bank 0033 has a full Solar Trance gauge.
A Sol Flare from the west landed for 241 HP at the end of Sabata's
lunge. After Django returns, a second Flare from the same spot misses.
Move east to put Sabata back in view. The second successful Flare
leaves him at 805 HP and starts the next phase. The two contacts took
413 measured polls without damage or exposure. The original ROM
matches for 4,776 polls from boot.

Sabata raises ice traps along the center row after the dialogue.
Django takes the north lane and lands Sol Prominence when Sabata
stops on the west side. He crosses to the northeast while Sabata
retreats south, waits for Solar Trance to expire, and draws the sword.
Two hits on the next landing bring Sabata below 403 HP and trigger
the final phase without damage or exposure to Django. The 1,176-poll
segment agrees with the ROM from boot through all 5,952 polls.

The final-phase take clears the first orb ring by stepping south
immediately after dialogue. A guard touch and three sword contacts
force Sabata away with 233 HP. Django crosses the first pursuit spin
once for 20 life. The second ring is in the south. Django leaves its
east side as the boss throws, then approaches again from the north.
Another guard touch and one counter bring Sabata to 148 HP. The
1,232-poll segment scores six contacts, 11 attack-area frames, and
zero healing. The original ROM agrees from boot through 7,184 polls.

A clean full-fight replay starts the first three-hit combo during the
lunge before the active pursuit spin. It ends at 171 HP and leaves
Django at 280/280. Django crosses north toward the west at z1912 so
that Sabata's next route crosses the sunlight for 50 damage. Two
buffered hits on the last lunge defeat him. The trimmed combo removes
a third swing after the kill. The final fight has 6/6 contacts with
zero exposure and damage across 1,040 measured polls. The original
ROM agrees for 7,312 polls, ending in scene 4227 at story 113.

The full-battle scorecard covers the same bank 0033 controller stream
from the first lunge. It includes the deliberate guard touch in its
11 contacts and measures zero exposure or damage across all phases.
The footage covers the sunlight lures, Solar Trance, ice traps and
last sword counters. The existing ledger recipe drives both takes.

The Hresvelgr barrage divergence had an earlier cause. At poll 3500 the
original ROM has a live projectile pool at 0x0200F424. The stock port
has a null pointer. The initializer falls through with the positive
Thumb return address from `Anim_SetKeyframes` in r0. Its caller tests
only whether the result is negative. The generated-port patch returns
success explicitly. The matching unit passes at all 232 bytes.

The stock random cursor first differs at 4585 (0x265 versus 0x273).
With the repair, the pool pointer, both random cursors, sampled
random table and boss globals agree at every poll from 3500 to 4824.
As the barrage passes z2784, move west on the south rim. Both engines
then record the next sunlight hit from 819 to 769 HP on the same poll.
The measured take uses no attacks or items and leaves Django and
Trinity safe across 1,156 polls. The repaired build's boot-to-end
projection matches across 4,813 polls.

The ground shots that follow the barrage turn and accelerate.
Several short sidesteps took 40 life. The selected retake runs
northwest from the fifth daylight hit, then loops south and east
once the second slam aims north. The next pass through daylight
leaves Hresvelgr at 719 HP. A north step avoids the volley that
cost 20 life when Django stayed on the east rim. Django and Trinity
take zero damage in the 1,130-poll take, and the repaired port
agrees with the original ROM from boot through all 5,924 polls.

Waiting out the trailing shot before approaching Trinity saves 20
life. Grip on the east side and pull west during the next gust.
The south rim at x3570, z4057 draws three daylight hits, from 719
to 569 HP. Over 1,508 measured polls Django and Trinity take zero
damage. The repaired port projection agrees for 7,432 polls.

The next volley has a gap toward x3674, z3713. Crossing it adds a
daylight hit before the third gust. Django tows Trinity north and
returns to the east rim for two more hits. Taking the north step
while the follow-up volley winds up keeps Django outside it. This
brings Hresvelgr from 569 to 419 HP with zero damage to Django
or Trinity. The full repaired projection agrees for 8,705 polls.

Django pulls Trinity north through a fourth gust. A southbound charge
tracks the player's x coordinate and an eastbound charge tracks z.
A late walk was caught and lost 60 life on release. An L dash across
the axis avoids the grab without moving the boss out of sunlight too
soon. Four charges go through the light and reduce 419 HP to 219.
Django moves to the east rim for four more hits, then waits out the
last barrage from the south rim. The next flight takes the last
19 HP, and the defeat sequence advances story 82 to 83. Together the
route draws 21 daylight hits. Neither ally takes damage. The
12,431-poll projection agrees on the repaired port, and the extended
native comparison agrees for all 9,650 polls after the gauge settles.

The full-battle take uses the opening wait at Continue to raise
the Sun Gauge. Both engines reach ten bars on poll 1812. Frequent
adjustment near the first gust's ending moved the mismatch between
polls. Raising the sensor at power-on left the displayed gauge at
zero. The Continue timing retains the entire controller stream and
adds the first gust to the native witness. Trinity's thorn-hit counter
stays at zero for all 10,688 measured polls.

The pilot can read the wind while choosing a route. In the first
gust, the native magnitude is eight at angle 64. The game adds
(0, +8) to the X/Z movement of both Django and Trinity. The observation
tracks the movement added by the actual player and tether routines,
including their terrain and eligibility checks. Rewinding to before
the gust clears both contributions and the next replay reproduces
them. The new replay witnesses also compare the published magnitude
and angle against the original ROM.

The full Nidhoggr interior duel starts from ordinary bank 0046 at scene
4915. Walking straight to the south edge of Saber range gives enough time
to attack before the grid is armed. One 127-damage hit closes the damage
collider for 15 ticks. A second puts cumulative damage past the stagger
threshold, and the stagger cancels the minions. Ten timed single strikes
finish the boss and the script returns Django to 4859 at story 145. He
keeps all 320 life over the 279-frame fight. The neutral comparison let
the grid populate and lost 15 life. Both the boss and its active minions
are now in the typed pilot view.

The deck victory can continue through the interior from bank 0045.
The dialogue advances story 143 to 144 and returns control at the
same position and Saber loadout as the later checkpoint. Django
uses the same timed strikes. The whole run has 41 contacts in 41
attempts and zero damage, exposure or healing through story 145.
The original ROM agrees across 8,897 polls. Four captioned excerpts
cover the deck cannons, weak points and interior duel.

Independent input playback from boot agreed on the original ROM for
4,363 polls in the Sabata extension and 2,175 in the Nidhoggr victory.
The [recipe index](../tools/pilot/coverage.md) records exact closing
states and the local video filenames.

The earlier bank 0045 ship fight begins at story 143. Wait for the 250-frame
cannon cooldown in the starting lane. Fire from middle, north, then south,
reaching each rail before the boss's moving attack crosses it. The three
shells take 1,164 HP off the exterior form, and four attack parts fall.
A trial moving straight back north after the third shot crossed an active
sweep and lost 46 life. Waiting twelve additional polls before crossing
via z2910 leaves the sweep behind Django. As the last part turns north
toward the middle lane, fire the reloaded middle cannon to intercept it.
This clears all five opening parts and starts the retreat with no damage
or exposure over 706 measured frames. The full projection agrees over
2,469 polls. A stationary retreat scout lost 46 to an attack aimed at
Django's earlier position. Moving east after the opening avoided it and
reached mode 4 at full life.

In the second wave, a single cannon blast can destroy two parts near the
same line. The measured second-wave route uses seven shots for nine parts.
It keeps Django at 320/320 with zero exposure or healing. The falling
shots lock their ground targets separately. A return to the first target
before it landed lost 46 life. The last part's homing shot intercepted
the middle shell in several trials. Drawing it north before returning
to the middle let the next shell reach the part and advance to mode 5.
The original-ROM projection agrees from boot through 4,221 polls.

The final bank 0045 take steps south during the withdrawal, waits outside
the bridge's landing area, and crosses into the gallery once the impact
is past. Two separate 1,231-HP groups open for 600 polls. The original
three-hit combo route connected but used too much time to get back.
Repeated single strikes after one turn per target left enough time to
cross the bridge again just before retraction. All twenty hits connected.
Django reached the interior with all 320 life, no healing and no measured
exposure. The original-ROM projection agrees across 5,879 polls.

In the Hresvelgr arena, bank 0023 offers Dark Trance, and the Solar Trance
slot is empty. Dark Trance did not reach the airborne target in the trial.
From the central root, a short Spread shot at a low pass took 2 HP with
zero damage to Django or Trinity. A longer charge missed the same opening.
At ten sun bars, standing on the far east rim puts the skylight beneath
the west-side flight. Four passes remove 200 HP while Django and Trinity
stay unharmed. The original ROM matches over 3,657 polls. Switching to
the south rim after the gust produced another 50-HP hit on the port.
The original ROM takes a boundary attack at frame 4692 and pushes
Django north, so the fifth hit is outside the verified route.
