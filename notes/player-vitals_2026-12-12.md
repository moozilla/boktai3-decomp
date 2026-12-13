# The number over the player's head

Tags: #player #contact #damage #port #studio #0815E1F0 #0815E8A4 #0813B6D2

A player losing 76 life in front of Vanargand made an earlier guess about
particles testable. Follow the integer that changes when the life bar moves.
The call that displays the number and subtracts it reads the amount from
a different field. Follow that field from the same starting state to find
the attack response on the previous frame.

## Reproduce the hit

The local save bank's 0070 continues to scene 6165. In Studio's Play page
hold Up for 15 frames, B for 3, wait 15, B for 3, wait 15, A for 3, wait 24.
Or run `node --test port/tests/call_watch.mjs` after building the port and
types. The [agent procedure](../tools/studio/play/README.md#follow-a-change-back-to-c)
uses the same actions. In this save the player is at 0200A374. Other starts
can allocate it elsewhere. Read the first pointer at 02000580 to find it.

| Input frame in the port | mGBA frame | PC of the halfword store | Field | Before | After |
| --- | --- | --- | --- | ---: | ---: |
| 1748 | 1952 | 0815E626 | pendingDamage (+442) | 0 | 76 |
| 1749 | 1953 | 0815EB12 | life (+424) | 460 | 384 |
| 1749 | 1953 | 0815EB1A | pendingDamage (+442) | 76 | 0 |

The two frame counters have different origins. Align input reads at
`Input_UpdatePadStates`, 08219B24. The two runs agree on all sampled
state at 1,767 reads and on the final 240 by 160 image. A second mGBA
run with `watch 0200a798:20` in the same harness script identifies the
actual stores above. Those PCs are halfword stores in the cartridge
image. The Wasm call observer alone only bounds a change by calls and
returns. It cannot tell which Thumb instruction wrote the value.

## Why the amount is pending

In `PlayerContact_ApplyResponse`, the hit replaces the current amount
only if larger. `PlayerContact_ApplyTerrainDamage` accumulates terrain
costs and periodic losses into the same amount, uses it in
`DamageNumberDisplay_Show`, subtracts it down to a floor of zero, then
clears it. Link play adds rather than taking the maximum in
`src/link/player/Player_ApplyContact.c`. Both paths spend the field as
life. It is also cleared on action transitions. Particle events can add
one, but a count of emitted particles fails to explain the other writes.
`PlayerCue_InitCollider` uses one tenth of the field for outgoing power.
The name describes the usual consumer and does not assert that every
increment results in lost life.

## Check the two pairs independently

`Player_IncreaseLifeTowardLimit` caps +424 at +426 and
`Player_SubtractLifeNonlethal` floors it at one. `Player_AddEnergy`
caps +428 at +42A and `Player_SubtractEnergy` floors that one at zero.
The script options for restoring full life and energy use the corresponding
maxima in `Player_InitializeStatsFromScript`. These are `life`, `maxLife`,
`energy` and `maxEnergy` in both the C and generated port types.

Older external experiments which refer to `currentStatA`, `maximumStatA`,
`currentStatB`, `maximumStatB` or `particleEmissionCount` need the new
member names. Keep historical reports in their original vocabulary.
