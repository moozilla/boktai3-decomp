# Vanargand's opening break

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
