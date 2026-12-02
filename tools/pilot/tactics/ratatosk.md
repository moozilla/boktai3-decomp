# Ratatosk's volleys and clones

Tags: #port #coverage #ratatosk #play

From bank 0065, reach the southwest side of Ratatosk's first landing
while he is moving along the north and west edges. Stay about 235 world
units from his collider. Stepping in while he is traveling resulted in
a 21-HP body collision. `AnimationActor_UpdateProjectileSequence`
reopens the hurt collider in sequence 2. The west approach leaves
projectile space for two three-hit combos, which take 744 HP.

Walk south and watch the traveling shot with
`SpriteActor_AdvanceContactState` move into the retreat lane. The
selected sidestep starts while it is still airborne near z2413. Turn
east to leave its target before it descends. Holding position or
continuing south took a 38-HP hit. Waiting fourteen more frames before
turning east also got caught. The selected route leaves the volley
without damage or exposure.

`Ratatosk_OnDamageCollision` counts repeated attack categories within
120 frames. `Ratatosk_UpdateAttackSelection` enables the corresponding
interrupt branches after a health-phase change. Reassess the new
attack phase before repeating the first-volley pattern.

After the first volley, Ratatosk walks around the south side to
(3219, 2916). The stationary center path crosses his body. Go north
to (3080, 2700) and start a combo while he is still moving as the
range drops below 315 units. Attacking after the orbit animation starts
left Django in the 30-damage volley. With the early start he finishes
just as the shots spawn and can retreat west along z2520.

`Ratatosk_UpdatePlayerOrbitAttack` enters the capture sequence if a shot
sets the hit timer. When the first volley misses, he instead moves again
and animates another volley. Approach the west side of the next path
from (1948, 2310). Two hits from there pass the first health threshold.
Leave south before the next volley spawns.

The third orbit volley misses if Django crosses to (1940, 2490)
before Ratatosk turns back east. Wait for him to finish that attack
and begin his westbound move. Stop at (1350, 2495) rather than
closing straight in. `Ratatosk_UpdateCloneAttack` closes the hurt
collider during its windup. A combo lands before it closes, and a
second lands when sequence 2 begins and the collider reopens. Retreat
east before the clones cover the flank. Several closer approaches
took 25 life as the clone animation advanced.

Walk east to (2270, 2475), then north to (2120, 1710) to go around
the active clones. In sequence 3, the interrupt flag appears one poll
before Ratatosk's new hurt-collider position reaches (2098, 1444).
Wait until he is within sword reach. `Ratatosk_ApplyQueuedDamage`
triples the 119-damage strike to 357 and enters knockback, closing the
collider while the clones disperse. Extra combo swings miss.

`Ratatosk_UpdateSunOrbPlacement` chooses a position based on Django
when it starts. Approach after Ratatosk appears at that position.
Moving before he chose it put the opening on the opposite side of
Django and left him in a 63-damage attack in two trials. On the verified
route, a combo at the first orb takes him below the final health
threshold. Later arrivals leave time for one swing before relocation.
Stop roughly 265 units away, confirm mode 11 and the open collider,
strike once, and wait for him to move. Eleven such strikes finish
the boss with every swing landing and no exposure. Advance the
post-fight dialogue to regain control in 6195 at story 172.
