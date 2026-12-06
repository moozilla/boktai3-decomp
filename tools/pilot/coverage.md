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

## White Forest Ghoul

`pilot-white-forest-ghoul.json` starts from ordinary bank 0029 and reaches
scene 3917 at story 96. The held-back fight starts at poll 6062, with Django
at 220/220 and the Ghoul at 175 HP. The 900-poll budget, sword 10, lens 0,
banked armor, zero items and fixed sensor/clock applied to all three runs.
The baseline used the same approach prefix, a single swing per press, and
27 neutral frames before it reassessed range. All three defeated the Ghoul.

| Run | Fight polls | Gross damage | Attacks without contact | Healing | Result |
|---|---:|---:|---:|---:|---|
| Held-back first attempt | 250 | 14 | 0 / 3 | 0 | Tied both baseline metrics |
| Matched baseline | 301 | 14 | 0 / 3 | 0 | Took the disc during its slower swing sequence |
| Selected attempt 2 | 252 | 0 | 0 / 3 | 0 | Cut damage by 14 with the same hit fraction |

The first attempt made three separate swings. The last one connected, but
the disc also hit Django. The second attempt used one deliberate combo at the
same opening. The ROM projection identifies the Ghoul by registry type 4
and actor ID 58725, after the Ghost with type 23. It was observed at 175, 109,
40 and −32 HP. Both engines reached story 96 and scene 3917 with defeated
Ghoul HP −32, Django HP 220/220, position (1141, 256, 1481), no held keys
and all presence bits at closing poll 6315. The pilot's separate raw
witnesses also agree that the Ghoul entered its defeat state. The caption
identifies attempt 2 in `build/pilot/video/white-forest-ghoul.mp4`.

## Earlier bank takes

These eight takes and the fireball took place before the lane 6
prospective-lock rules. Each was played on an ordinary bank battery. The
standalone native witnesses in `tools/pilot/segments/` and the full fixed
`portcov-v1` projection both passed locally. Each closing row has saved
life equal to the active life shown, all three presence bits, and no held
keys. Boot through closing poll is the ledger interval. The measured start
column locates the objective inside that interval. A short neutral tail
keeps the ending inside the replay after the objective.

| Recipe suffix | Measured start poll | Closing poll | Scene / story | Life | Player position | Reviewed objective |
|---|---:|---:|---|---:|---|---|
| `hresvelgr-first-gust` | 1741 | 2732 | 3588 / 82 | 145 | (2948, 512, 2030) | Django and Trinity are unhurt through the first gust |
| `hresvelgr-central-root` | 2731 | 3717 | 3588 / 82 | 145 | (2443, 629, 2426) | Three Earth hits raise the central root and one elevated swing takes 3 HP |
| `ancient-tree-coffin` | 1761 | 4855 | 3641 / 84 | 204 | (1914, 512, 1920) | CD23 leads to 3641 with Django still attached and the coffin at 1,200/1,200 HP |
| `white-forest-bomber` | 1741 | 8043 | 3917 / 96 | 200 | (2438, 256, 896) | The fire corridor is toggled and gun frame 9 is owned on return |
| `white-forest-trinity-wall` | 10492 | 12272 | 3938 / 98 | 184 | (2438, 512, 2944) | The Luna Bomber shot opens the breakable wall and story advances to 98 |
| `white-forest-ice-plate` | 12261 | 14654 | 3955 / 98 | 184 | (640, 512, 1670) | Block 0x1895 holds D8E5, CD23 opens and the hazard in 3955 starts at 20 HP |
| `white-forest-frost-lens` | 14459 | 16289 | 3984 / 99 | 144 | (1407, 256, 1399) | Both guardians are defeated in 3984 and Frost is in the inventory |
| `sabata-sunlit-lunge` | 1761 | 2338 | 4233 / 113 | 280 | (2224, 256, 1544) | Sunlight takes 50 HP off Sabata while Django sidesteps at full life |

Local checks used the `origin/main` projection and mGBA harness against the
pilot worktree's port. The coordinator should use the combined revision's
entry instrumentation to calculate the address intersection and final
coverage credit. The per-take numbers in the pilot score are port entries.

## Sabata returns to the light

`pilot-sabata-return-to-sun.json` extends the clean opening from bank 0033.
From the north lane, Django re-enters the center column as Sabata retreats
east, then pulls back north when Sabata commits to pursuit. Holding the
sunlit end of the column and renewing pursuit from the center draws
six passes. Sabata drops from 1,612 to 1,312 across the take. Django stays at
280/280 with zero weapon attacks, healing or attack-volume exposure across
2,600 measured polls. The close at poll 4362 has scene 4233, story 113,
saved and active life 280, position (2440, 256, 1688), neutral keys and all
presence bits. All 4,363 polls matched the original ROM. This is an extended
opening to the boss fight. The clip is `build/pilot/video/sabata-return-to-sun.mp4`.

## Sabata Solar Trance

`pilot-sabata-solar-flare.json` loads bank 0033 and plays the six sunlight
passes before the measured Solar Trance take. Two Sol Flares bring Sabata
from 1,312 to 805 HP. Both attacks connect, with no damage, healing or
exposure in 413 measured polls.

The measured start is poll 4361. At closing poll 4775, both engines show
scene 4233, story 113, saved and active life 280, position (2468, 256, 2440),
neutral keys and all three presence bits. All 4,776 polls agree. The
normal-speed clip is `build/pilot/video/sabata-solar-flare.mp4`.

## Sabata ice lanes

`pilot-sabata-ice-lanes.json` continues from the Solar Trance take on bank
0033. Django stays north of the traps, uses Sol Prominence on the western
landing, then moves to the northeast and draws the sword after Solar Trance
expires. Three contacts bring Sabata from 805 to 402 HP, with no damage,
healing or exposure across 1,176 measured polls.

The measured start is poll 4774. At closing poll 5951, both engines show
scene 4233, story 113, saved and active life 280, position (3252, 256, 1536),
neutral keys and all three presence bits. All 5,952 polls agree. The clip
is `build/pilot/video/sabata-ice-lanes.mp4`.

## Nidhoggr interior duel

`pilot-nidhoggr-duel.json` loads ordinary bank 0046 in scene 4915 at story
144 with sword 19 and 320/320 life. The opening walk ends just inside
Saber reach. Each swing waits for the damage collider to recover, and
the accumulated hits stagger Nidhoggr before the grid takes over.
Ten contacts remove all 1,198 HP and trigger death state 8. The script
then returns Django to scene 4859 at story 145.

The measured start is poll 1771. Django takes no damage, uses no healing,
and overlaps no live attack volume in 279 fight frames. All ten attacks
connect. At closing poll 2174, both engines show scene 4859, story 145,
saved and active life 320, position (1152, 768, 2688), no held keys and
all three presence bits. The ledger projection agrees over 2,175 polls.
The standalone replay also checks Nidhoggr's exact HP and phase across
the encounter. The normal-speed clip is `build/pilot/video/nidhoggr-duel.mp4`.

## Nidhoggr full battle

`pilot-nidhoggr-full-battle.json` starts from bank 0045 in scene 4906 at
story 143. Django clears the deck waves, strikes both weak points, and
goes inside. The interior duel starts when the dialogue releases movement
and Nidhoggr has 1,198 HP. The same center-column approach and ten paced
Saber strikes finish him.

All 41 attacks connect across the four phases. Django takes zero damage
in all three scenes, uses no healing, and overlaps no active attack
volume in 7,122 player-present frames. The measured start is poll 1761.
At closing poll 8896 both engines show scene 4859, story 145, saved and
active life 320, position (1152, 768, 2688), neutral keys and all presence
bits. The full projection agrees over 8,897 polls. The standalone proof
also checks the cannon controls, both exterior HP groups and interior HP.

The video is a 45.27-second selection of four full-speed excerpts from
the uncut input movie. It is `build/pilot/video/nidhoggr-full-battle.mp4`.

## Nidhoggr deck cannons

`pilot-nidhoggr-deck-cannons.json` loads ordinary bank 0045 in scene 4906
at story 143. Django waits for the cannon cooldown and fires the middle,
north, and south cannons, then returns to the middle cannon and leads
the last moving part with a fourth shot. The shells bring Nidhoggr from
6,609 to 5,154 HP and destroy all five opening parts. The boss enters
retreat mode 3. Django has 4/4 accepted activations, zero damage,
zero healing, and zero attack-area exposure over 706 measured frames.

The measured start is poll 1761. At closing poll 2468, both engines show
scene 4906, story 143, saved and active life 320, position (4220, 256, 2696),
no held keys and all three presence bits. The projection agreed across all
2,469 polls. The standalone witnesses independently compare the boss's
part health and mode and each cannon's timer, phase, and shell pool. The clip is
`build/pilot/video/nidhoggr-deck-cannons.mp4`.

## Nidhoggr deck second phase

`pilot-nidhoggr-deck-second-phase.json` starts from the same bank 0045.
The opening cannon movie leads into this measured take. Django clears
all nine second-wave parts with seven cannon shots, keeping 320/320 life.
The take scores 7/7 activations, no healing, and zero exposure across
1,752 measured polls. Nidhoggr has 2,535 HP and enters mode 5.

The measured start is poll 2467. At closing poll 4220, both engines show
scene 4906, story 143, saved and active life 320, position (4448, 256, 2704),
no held keys and all three presence bits. The projection agrees across
4,221 polls. The normal-speed clip is
`build/pilot/video/nidhoggr-deck-second-phase.mp4`.

## Nidhoggr deck defeat

`pilot-nidhoggr-deck-defeat.json` loads bank 0045 and plays both cannon
phases before the measured bridge take. Django crosses after the bridge
lands, delivers ten Saber hits to each weak point, and returns to the
deck before retraction. The take scores 20/20 strikes with zero damage,
healing or exposure in 1,654 measured game frames.

The measured start is poll 4219. At closing poll 5878, both engines show
scene 4915, story 143, saved and active life 320, position (2944, 256, 3712),
no held keys and all three presence bits. The projection matches across
5,879 polls. Standalone witnesses also compare both body HP groups and
the bridge and attack states. The normal-speed clip is
`build/pilot/video/nidhoggr-deck-defeat.mp4`.

## Hresvelgr skylight

`pilot-hresvelgr-skylight.json` loads ordinary bank 0023 at story 82.
After the first gust, Django goes around the far edge of the skylight
with a full Sun Gauge. Four passes through the light take Hresvelgr from
1,019 to 819 HP. Over 876 measured polls, Django stays at 145/220,
Trinity takes no thorn hits, and attack-area exposure is zero. Django
uses no weapon attacks or healing.

The measured start is poll 2779, after allowing the sun sensor to settle.
At closing poll 3656, both engines show scene 3588, story 82, saved and
active life 145, position (4076, 512, 3698), neutral keys and all three
presence bits. The ledger projection agrees across 3,657 polls. The
standalone checks also include the Sun Gauge, Hresvelgr's HP and Trinity's
position and thorn hits. The clip is `build/pilot/video/hresvelgr-skylight.mp4`.

## Sabata orb volleys

`pilot-sabata-orb-volleys.json` loads bank 0033. The measured take starts
after the ice-lane sequence, when Sabata has 402 HP. Django waits beyond
the first ring, counters the lunge, and leaves the next thrown orb behind
by sprinting north along the east lane. Sabata has 148 HP at the closing
counter. Two of the six sword contacts draw a lunge without HP damage.
The first pursuit spin costs 20 of Django's 280 life. The take uses no
healing and records 11 attack-area frames in 1,232 measured polls.

The measured start is poll 5950. At closing poll 7183, both engines show
scene 4233, story 113, saved and active life 260, position (3145, 256, 3296),
neutral keys and all three presence bits. The projection matches
across 7,184 polls. The standalone proof also compares Sabata's HP at
each measured poll. The 20.53-second clip is
`build/pilot/video/sabata-orb-volleys.mp4`.

## Sabata defeat

`pilot-sabata-defeat.json` plays the first three phases from bank 0033.
After the first orb ring, Django touches Sabata's guard and starts a
three-hit combo early enough to interrupt the pursuit spin. Retreating
across the north lane draws him through sunlight. Django counters the
last lunge with two strikes, then returns to scene 4227 at full life.

All six attacks connect, two of them in the closing counter. The final
fight scores 1,040 polls with zero damage, exposure or healing. The
recorded interval including the exit is 1,356 polls. It starts at
poll 5950. At closing poll 7311 both engines show scene 4227, story 113,
saved and active life 280, position (2432, 256, 3570), neutral keys and
all three presence bits. The projection agrees across 7,312 polls.
The 11.83-second clip is `build/pilot/video/sabata-defeat.mp4`.

## Sabata full battle

`tools/pilot/segments/sabata-full-battle.mjs` keeps the score from
the opening lunge to the return to scene 4227. It records six sunlight
hits, two Sol Flares, Sol Prominence, and the timed sword sequence.
Django closes at 280/280 with 11/11 attack contacts, including the
deliberate guard touch. Across 5,545 player-present frames he takes
zero damage, spends zero frames in measured attack areas, and uses
no healing.

The native comparison includes Sabata's HP at each of 5,549 measured
polls. The full-battle measurement begins at poll 1761. Both takes use
the same `pilot-sabata-defeat.json` ledger recipe because the input,
sensor settings, and closing poll 7311 are identical. The 33.9-second
video uses six excerpts at full speed. See
`build/pilot/video/sabata-full-battle.mp4`.

## Hresvelgr boundary pass

`pilot-hresvelgr-boundary-pass.json` starts from bank 0023 and follows
the initial four skylight passes. The measured take crosses the south
rim as Hresvelgr's barrage moves down the east side. The next low flight
enters daylight and takes 50 HP, leaving 769 HP. Django and Trinity
take zero damage. There are zero attacks, healing items and exposed
frames across 1,156 measured polls.

The measured start is poll 3655. Closing poll 4812 shows scene 3588,
story 82, saved and active life 145, position (3716, 512, 4065), neutral
keys and all three presence bits. The projection agrees across 4,813
polls on the [repaired port build](README.md#run-a-segment). The
standalone proof includes the pool pointer, Hresvelgr's HP and
Trinity's position and thorn hits. The five-second clip is
`build/pilot/video/hresvelgr-boundary-pass.mp4`.

## Hresvelgr ground slams

`pilot-hresvelgr-slam-loop.json` continues from the fifth daylight hit.
Django retreats northwest before the first ground wave reaches the rim.
The second slam aims north. Django loops south and east, drawing the
next flight across the light to leave Hresvelgr with 719 HP. He steps
north to clear the return volley. The 1,130 measured polls include
zero strikes, damage, healing or attack-area exposure. Trinity takes
zero thorn hits.

The measured start is poll 4792. Closing poll 5923 shows scene 3588,
story 82, saved and active life 145, position (4028, 512, 3513), neutral
keys and all three presence bits. The projection agrees across
5,924 polls on the [repaired port build](README.md#run-a-segment).
The 18.83-second clip is `build/pilot/video/hresvelgr-slam-loop.mp4`.

## Hresvelgr south rim

`pilot-hresvelgr-south-rim.json` follows the ground slams on bank 0023.
Django waits out the residual shot and returns to Trinity from the
east. He pulls west during the gust, then holds the south rim at
x3570, z4057 for three low flights. Hresvelgr ends the take at 569 HP.
The take scores 1,508 polls and zero damage to Django or Trinity,
healing, attacks or exposure.

The measured start is poll 5922. Closing poll 7431 shows scene 3588,
story 82, saved and active life 145, position (3570, 512, 4057), neutral
keys and all three presence bits. The projection agrees across
7,432 polls on the [repaired port build](README.md#run-a-segment).
The 25.13-second clip is `build/pilot/video/hresvelgr-south-rim.mp4`.

## Hresvelgr north gust

`pilot-hresvelgr-north-gust.json` steps north through a gap in the
volley. This draws Hresvelgr across one edge of the skylight before
Django pulls Trinity against the third gust. He returns to the east
rim and draws two more hits, leaving Hresvelgr at 419 HP. The
1,273 measured polls include zero damage to Django or Trinity,
zero attacks, zero healing, and zero attack-area exposure.

The measured start is poll 7430. Closing poll 8704 shows scene 3588,
story 82, saved and active life 145, position (4074, 512, 3443), neutral
keys and all three presence bits. The projection agrees across
8,705 polls on the [repaired port build](README.md#run-a-segment).
The 21.23-second clip is `build/pilot/video/hresvelgr-north-gust.mp4`.

## Hresvelgr defeat

`pilot-hresvelgr-defeat.json` starts from bank 0023. After the prior
daylight hits, Django pulls Trinity north through the fourth gust,
then uses four perpendicular dashes to avoid the tracking charges.
Both rims draw the final low flights into sunlight. Hresvelgr falls
after 21 daylight hits across the whole route. Django keeps his
starting 145/220 life and Trinity takes zero thorn hits.

The final 3,242-poll fight uses zero attacks or healing and has zero
damage or attack-area exposure. The measured interval through the
end scene is 3,726 polls. It starts at poll 8703. At closing poll
12430 both engines show scene 3588, story 83, saved and active life
145, position (3710, 512, 4065), neutral keys and all presence bits.
The [repaired port build](README.md#run-a-segment) agrees across 12,431
polls from boot. A separate comparison checks boss HP, the projectile
pool, Trinity and the player across 9,650 polls from the settled Sun
Gauge to the ending. The 59.83-second clip is
`build/pilot/video/hresvelgr-defeat.mp4`.

## Hresvelgr full battle

`pilot-hresvelgr-full-battle.json` uses the same bank 0023 and
controller stream as the defeat take. It raises the sensor at Continue
during the opening wait. The port and original ROM both reach ten
bars at zero-based poll 1812. Raising it after the first gust, as in
the defeat take, let the port reach ten bars five polls earlier.

The measured window starts at poll 1741, before the first gust, and
includes all 10,688 polls through story 83. Django takes no damage,
makes no attacks, uses no healing, and spends zero measured frames in
attack areas. The native comparison verifies zero thorn hits on Trinity
at every measured poll. The closing state at poll 12430 is unchanged,
with both engines at scene 3588, story 83, position (3710, 512, 4065)
and Django's banked 145/220 life. The full projection agrees across
12,431 polls with the [repaired port build](README.md#run-a-segment).
There are 1,342 observed port functions. The 43.07-second video shows
the rescues, low flights, charges and defeat in eleven full-speed
excerpts. See `build/pilot/video/hresvelgr-full-battle.mp4`.

## Ratatosk first volley

`pilot-ratatosk-first-volley.json` starts from ordinary bank 0065 in
scene 5965 at story 170. The west flank reaches the open collider once
Ratatosk starts the volley. Two combos lower his life from 4,040 to
3,296. Django lures the falling blast south, crosses east, and keeps
his banked 372/410 life. The 521-poll fight has six contacts from six
attempts, zero damage, zero attack-area exposure and zero healing.

The native witness includes the damage-collider position, HP and attack
phase for all 545 measured polls. The independent projection agrees
from boot through closing poll 2287, with Django at (1948, 512, 2888)
in the same scene and story. The port records 1,293 function entries.
The 9.1-second captioned clip is
`build/pilot/video/ratatosk-first-volley.mp4`. See the [fight
tactic](tactics/ratatosk.md).

## Ratatosk orbit counter

`pilot-ratatosk-orbit-counter.json` continues from the first-volley
take on bank 0065. One three-hit combo meets Ratatosk at the end of his
eastbound approach. Django backs west before the orbit volley, meets the
second approach with two strikes, then retreats south. Ratatosk falls
from 3,296 to 2,681 HP and enters health phase 1. All five strikes
connect over 422 fight polls with zero damage, healing or attack-area
exposure. Django keeps 372/410 life.

The measured interval begins at poll 2286 and compares 442 native
polls, including Ratatosk's HP, collider position, attack and health
phases. The full projection agrees across 2,730 polls. The closing
observation is scene 5965, story 170, position
(2140, 512, 2840), neutral keys, and all three presence bits. The
port records 1,308 function entries. See
`build/pilot/video/ratatosk-orbit-counter.mp4` for the 7.37-second
normal-speed clip.

## Ratatosk clone counter

`pilot-ratatosk-clone-counter.json` continues from the orbit take on
bank 0065. Django stays northwest of the last orbit volley. From the
north side of Ratatosk's west landing, he lands one combo before the
clone windup, waits for the hurt collider to reopen, lands a second
combo, and retreats east. Ratatosk loses 744 HP and ends at 1,937.
All six strikes connect, with zero damage, exposure, or healing over
451 fight polls. Django keeps his banked 372/410 life.

The measured interval begins at poll 2728. All 463 native samples and
the full 3,193-poll projection agree. At closing poll 3192 Django is in
5965, story 170, at (1760, 512, 2496), with neutral keys and all three
presence bits. The port records 1,326 function entries. See the
7.73-second clip at `build/pilot/video/ratatosk-clone-counter.mp4`.

## Ratatosk sun orb

`pilot-ratatosk-sun-orb.json` goes around the clones and waits for
Ratatosk's relocation. One hit in the interrupt window takes 357 HP
and clears the clones. Wait for his next location to become visible,
then close east of the arena center and land three more hits during
orb placement. Ratatosk reaches 1,208 HP and health phase 2. Django
stays at 372/410 with four contacts in four attempts and zero damage,
exposure, or healing in all 441 measured polls.

The measured interval begins at poll 3191 and the projection agrees
through closing poll 3633. Django stands at (2652, 512, 1568) in
5965 at story 170 with neutral keys and all three presence bits.
The port records 1,353 function entries. The 7.37-second clip is
`build/pilot/video/ratatosk-sun-orb.mp4`.

## Ratatosk full battle

`pilot-ratatosk-full-battle.json` plays the full fight from ordinary
bank 0065. The first four phases use the same controller stream as
the standalone takes. In the last phase, Django reaches the edge of
sword range after each orb placement and waits for the relocation
between strikes. All eleven final-phase attacks land over 976 fight
polls. The fight ends in scene 5965, and the dialogue that follows
brings Django to scene 6195 at story 172.

The continuous score covers 4,343 player-present frames in scenes
5965, 5952 and 6195. Django keeps 372/410 life, with all 32 attacks
connecting, zero damage, zero exposure and zero healing. The 4,351
native samples begin at poll 1741. The independent projection agrees
across 6,094 polls. At closing poll 6093, Django stands at
(1730, 256, 3782) with neutral keys and all three presence bits.
The port records 1,717 function entries. The 33.1-second clip shows
nine full-speed excerpts. See `build/pilot/video/ratatosk-full-battle.mp4`.

## Vanargand first break

`pilot-vanargand-first-break.json` starts from ordinary bank 0070 in
scene 6165 at story 187. Django enters sword range while the claws
are high. Two pairs of hits cut the central target from 8,004 to
7,316 HP and force its first break. Django moves east as Vanargand
goes up for the descent. The 237-poll fight has four contacts from
four attempts, zero damage, zero exposure and zero healing. Django
keeps 460/460 life. Both claws are active at the opening of mode 1.

The measured interval begins at poll 1741. All 253 native samples
agree on the state, mode, HP and break counter. The independent
projection agrees across 1,996 polls. Both engines close in scene
6165, story 187, at (1600, 256, 1312) with neutral keys and all three
presence bits. The port records 1,188 function entries. See the
4.23-second clip at `build/pilot/video/vanargand-first-break.mp4`.

## Vanargand left claw

`pilot-vanargand-left-claw.json` continues from the first break on
bank 0070. Three two-hit combos reduce the left claw from 598 to 82
HP. Django waits for the right claw to commit to a grab and leaves
its target square. A single hit disables the left claw once it lowers
again. The seven strikes all connect across 293 fight polls. Django
keeps 460/460 life with zero damage, attack-area exposure or healing.

The native comparison starts at poll 1994 and agrees across all 313
measured polls, including the claw health values and right claw
action and phase. The full projection agrees for 2,309 polls. At
closing poll 2308 Django stands at (760, 256, 1792) in scene 6165,
story 187, with neutral keys and all three presence bits. The right
claw remains at 598 HP and the central target at 7,316 HP. The port
records 1,211 function entries. See the 5.23-second clip at
`build/pilot/video/vanargand-left-claw.mp4`.

## Pirate Island coffin

`pilot-pirate-island-coffin.json` starts from ordinary bank 0047
in scene 4587 at story 146. Django approaches three Slimes during their
wait animations and lands three two-hit combos. The northern Slime
splits off a 5-HP Slime. Django keeps his distance from its roll during
`Slime_ResetAnimation` and takes it with a single timed strike.
A closer approach in the trial lost 8 life.

After clearing the room, grip the coffin from the east. Pull around
the blocked corner through (1440, 2100), (1450, 2615) and (1150, 2720).
The last waypoint lines up the narrow ramp to CD22. The 271-poll
fight has seven contacts from seven attempts. Django takes zero
damage, exposure or healing across both rooms. The coffin keeps
1,200/1,200 HP at every resident poll and arrives still attached.

The native comparison starts at poll 1761 and agrees over all 575
measured polls. The `portcov-v3` projection and the recipe's named
arrival checks agree over 2,338 polls. Both engines close at poll
2337 in 4579, story 146, with Django at (1664, 512, 1146) and
340/340 life. The port records 1,435 function entries. The 9.6-second
captioned clip is `build/pilot/video/pirate-island-coffin.mp4`.

## Pirate Island Pile Driver generators

Bank 0048 enters scene 6248 at story 146. The outer ring triggers the
intro and releases the coffin. Django picks it back up and tows it into
the inner ring. Trinity's life decreases from 1,176 to 1,168 during the
entry sequence. The script restores it to 1,200 before the generator
shots. Django activates the south, west, north and east generators with
one shot each from inside the ring. The fourth generator settles with
Django still at 340 life and Trinity at 1,200 HP.

Django takes zero damage, zero healing and zero measured exposure in
1,073 player-present frames. The pilot credits 4 of 4 shots and measures
1,404 port function entries. The native replay compares the panel phase,
active generator count and coffin HP over 1,077 polls. The `portcov-v3`
recipe agrees over 2,844 polls and closes at story 147, scene 6248,
position (2212, 512, 1830). The 18-second captioned clip is
`build/pilot/video/pirate-pile-driver-generators.mp4`.

## Dark Castle Cloud Armor

Bank 0059 enters scene 5378 at story 164. The pilot takes CD23 into
5524 and waits for control. The east side gives room to approach during
the Armor's turn. One swing per opening keeps each strike outside the
Armor's contact cooldown. Stepping east and then west clears the wind
lanes. After five hits, Cloud Armor has 1,325 of 1,920 HP. Django moves
northwest and waits out the last gust at his banked 410 life.

The score covers both rooms and the 759-frame fight opening. All five
attacks connect. Django takes zero damage, zero healing and zero
measured attack-area exposure. The native witness checks boss HP,
behavior, action and damage collider position across 1,590 polls.
The port records 1,316 function entries. The `portcov-v3` recipe agrees
across 3,363 polls and closes in scene 5524, story 164, at
(1673, 512, 1967). The 17.5-second clip is
`build/pilot/video/dark-castle-cloud-armor.mp4`.

## Lost Paradise approach

Bank 0069 starts in scene 6138 at story 184. Django takes the outer
ramp to the scripted gate, crosses the center of the long bridge in
6142, and walks around the red hall in 6147 to its portal. The route
ends on the floor of the scripted Vanargand entrance in 6160 at
story 185. The later Vanargand battle begins in a separate scene.

Django keeps all 460 life. Across 3,517 player-present frames he uses
zero attacks and zero healing and has zero measured attack-area
exposure. The native witness checks the entrance actor's life and
phase across 3,529 polls. The port records 1,438 function entries.
The `portcov-v3` recipe agrees across 5,288 input polls and closes at
(1920, 256, 1670). The 14.9-second excerpted clip is
`build/pilot/video/lost-paradise-approach.mp4`.

## Pirate Island Flame Armor

Bank 0039 starts at story 127 in scene 4572, under the Lun patrol.
Django takes CD23 to 4579. He moves across the charge's line before
striking. Each of his three single swings removes 119 HP. The short
cardinal retreats reached by the fire burst in trial are replaced by
a northeast, northwest, and west retreat. Flame Armor resumes pursuit
with 1,125 of 1,482 HP and Django keeps all 280 life.

The 756-frame fight and both rooms show zero damage, healing and
measured attack-area exposure. The native witness compares HP,
behavior, action and the damage collider's position over 1,530 polls.
The port records 1,415 function entries. The `portcov-v3` movie agrees
across 3,289 polls and closes in scene 4579, story 127, at
(1497, 512, 1403). The 17-second video is
`build/pilot/video/pirate-flame-armor.mp4`.

## Dark Castle Dual Armor

Bank 0062 starts in 5931 at story 168. Django takes the lower passage
to 5846 and meets the Armor from the east edge. He moves west after
the first hit and south after the second, leaving the fire bursts
outside his path. The third hit reduces the Armor to 1,899 of 2,256 HP
and brings it into its guard stance. Django keeps his banked 351 of
410 life.

The 615-frame fight opening has three contacts from three swings,
zero damage, zero healing and zero measured attack-area exposure.
The 1,601-poll native witness checks boss HP, flags, behavior, action
and the damage collider position. The port records 1,308 function
entries. The `portcov-v3` recipe agrees over 3,360 input polls and
closes at (1128, 256, 2777) in scene 5846. The 14.5-second clip is
`build/pilot/video/dark-castle-dual-armor.mp4`.

## Pirate Island Pile Driver shadow

Bank 0048 starts at the same story-146 setup as the generator
take. Django recharges the gun to 250 before entering the arena
in 6195. He circles southwest as the shadow moves to the south
generator, then uses one shot to push it back over Trinity. He
withdraws west while all four generators drain the darkness
four times faster. The take closes with 1,580 of the starting
3,500 darkness remaining and the shadow still over the coffin.

Across the 645-frame opening, one shot connects. Django keeps all
340 life, Trinity retains 1,200 HP, and the score records zero heals
and zero measured exposure. The native witness checks the panel,
shadow position and state, active generators, coffin HP and
darkness for all 645 measured polls. The port records 1,515 entries.
The complete `portcov-v3` movie agrees through 4,114 input polls.
The 8.8-second clip is `build/pilot/video/pirate-pile-driver-shadow.mp4`.

## White Forest Frost Armor

Bank 0030 starts in 4006 at story 101 with Django at 240/240 life.
He equips the Flame Lens and the Bomber, takes CD23 to 4010 and walks
the center lane between the Slimes to 4017. The Frost Armor (kind 8,
1,230 HP) walks or runs toward Django, strafes inside four tiles and
charges along an axis when grid-aligned. Each step of the fight is
chosen by a 40-frame lookahead (`tools/pilot/tactics/lookahead.mjs`):
Django fires only when a trial of the shot connects with zero damage,
waits when standing still is safe, and otherwise takes the move with
the least damage and attack-area exposure. Ten Bomber grenades defeat
the Armor. Django then collects the Pile Parts (valuable 48) and the
story advances to 103.

The 2,064-frame fight has 10 contacts from 10 shots, zero damage,
zero healing and zero measured attack-area exposure; 4006 (445
frames), 4010 (738) and 4017 (3,226) all show zero damage. The native
witness checks the Armor's life, behavior and decision bytes over
4,417 polls. The port records 1,757 function entries. The
`portcov-v3` recipe agrees through 6,174 input polls and closes in
4017 at story 103, life 240/240, position (1660, 256, 1502) with the
boss absent. The 48-second clip is
`build/pilot/video/white-forest-frost-armor.mp4`.

## Reviewed outcomes for the earlier takes

On 2026-12-06 the 29 earlier pilot recipes gained reviewed closing
outcomes. Each has an `expectedOutcome` with scene, story and player
life at the measured start and closing polls plus the closing position.
Boss and room-actor takes add a `portcov-v3` sample of the target's HP
at both polls (Frost Lens lists every closing actor). The two Nidhoggr
takes that end in the interior duel keep `expectedOutcome` only,
because the projected boss HP at closing is not specific to the
defeat. Values were read from the strict ledger replays with
`node tools/portcov/describe-polls.mjs`, where the port and the ROM
agree at both polls.

## Sealed Prison Bronze Armor

Bank 0004 starts in 2799 at story 23 with Django at 98/100 life, the
starter sword and Sol lens. After the arrival lines he takes CD23 to
2803. The Bronze Armor (kind 0, `Armor_SelectAlignedAttack`, 360 HP)
lines up on an axis before swinging. Each sword swing is taken only
when a lookahead trial shows it connecting with a safe 60-frame
continuation; otherwise Django waits or steps out of line. Twenty-eight
swings defeat the Armor and the story advances to 24.

The 1,732-frame fight has 28 contacts from 28 swings, zero damage,
zero healing and zero measured attack-area exposure; 2799 (99 frames)
and 2803 (2,458) show zero damage. The native witness checks the
Armor's life, behavior and decision bytes over 2,561 polls. The port
records 1,565 function entries. The `portcov-v3` recipe agrees through
5,086 input polls and closes in 2803 at story 24, life 98/100, position
(1115, 256, 2369) with the boss absent. The 42.7-second clip is
`build/pilot/video/sealed-prison-bronze-armor.mp4`.

## Lost Paradise first Ooze hall

`pilot-lost-paradise-ooze.json` starts from bank 0069 (raw battery) in scene
6138 at story 184 with Django at 460/460. Django goes back through CD22 to
6156 and crosses its ten Oozes to CD22 with `crossGauntlet`: each 8-frame leg
along the planned route is taken only when a trial shows a clear
continuation. No attacks, zero damage, zero healing and zero attack-area
frames in all three rooms (1,332 measured frames). The reviewed outcome is
scene 6138, story 184, life 460 at poll 1013 and scene 6152, story 184,
life 460 at closing poll 2353; the strict replay agrees through 2353. The
clip is `build/pilot/video/lost-paradise-ooze.mp4`.
