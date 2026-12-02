# Nidhoggr interior duel

Tags: #port #play #coverage #nidhoggr

From ordinary bank 0046, take the center column of scene 4915 before the
first grid attack and stop roughly 300 world units south of Nidhoggr. The
Saber reaches the damage collider from that edge. A hit closes it while
`GridAttackActor.stun` runs. Wait for the collider to reopen before swinging
again. The bank's Saber dealt 127 per contact, so two hits crossed the
accumulated-damage threshold for a stagger. `NidhoggrDuel_UpdateStaggerState`
stops the active grid minions and returns the boss to idle. Each swing
advanced Django one small step. The last was still outside body contact.

The stationary trial let the grid spawn and lost 15 life. When more than
two minions become active, `NidhoggrDuel_UpdateCollidersAndPalette` closes
the damage collider. The selected approach and staggers kept the grid clear
and removed all 1,198 HP in ten attacks. `NidhoggrDuel_UpdateDeathState`
ran the completion scripts and returned Django to scene 4859 at story 145.
The recipe preserves this authored approach and timing.

From the bank 0045 deck victory, the landing at story 143 starts a
dialogue sequence. Advance it with A and wait for story 144, control
to return, and the boss to appear at 1,198 HP. The same center route
works from that start. Enter promptly while the damage collider is
open and before the first grid attack.
