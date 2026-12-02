# Vanargand's opening break and left claw

Tags: #port #coverage #vanargand #play

Bank 0070 starts in the scene 6165 arena with sword 26 and 460 life.
The central collider sits at (827, 256, 827). Close to roughly
(1180, 1180) from the center. The paired claw colliders are well
above the player during this approach.

`Vanargand_OnPartContact` starts a contact cooldown from the
attacking collider's response value. `Vanargand_ApplyPartDamage`
doubles the 86-damage contacts that reach the central collider.
The first two swings connect and the third attempt in the initial
combo misses during cooldown. Use two-hit combos and wait for
the collider to reopen between them. The fourth hit breaks the
central guard and starts `Vanargand_UpdatePaletteLeap`.

`Vanargand_UpdateDescendTrack` holds the central collider closed
and lands in the center. A stationary trial after the break lost
24 life. Step east to (1600, 1330) as the leap begins and wait for
mode 1. Django is outside the landing and both claws remain active.

Mode 1 closes the central collider. Approach the left claw from
(1140, 1510) and face it while it is within reach. Two pairs of
hits leave it at 254 HP. It sidesteps and disables its damage
collider. Follow to (1000, 1500) and wait for it to reopen before
the third pair of strikes. The claw goes up at 82 HP. A swing at the
raised claw missed even with the damage collider open.

The other claw starts action 13 while the left claw is high.
`VanargandCombat_UpdatePlayerApproach` copies the player's
position when its subphase changes to 1. Standing still or moving
before the capture target was set let it catch Django. After this
subphase starts, wait two polls, then move south to (940, 1890).
Turn west toward (770, 1810). The right claw takes its timeout
branch. When the left claw drops below y550, one strike disables it.
