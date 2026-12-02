# Ratatosk's first volley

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
