# Real-scene port coverage fixtures

Tags: #port #coverage #scripts #actors #menu

## Solar Bank deposit

[Recipe](../tools/portcov/recipes/solar-bank-deposit.json) starts from the
ordinary translation checkpoint `0066`, generated with the bank tooling and
verified by SHA-256. The RTC is fixed at 2025-11-13 12:00 UTC and the raw sensor
stays at 232. Controller input selects Bank/Loan on the San Miguel town map,
walks to the right booth, opens Solar Bank, and deposits four units.

The map uses registry key `3F74` at GCL 2554. Map selection 6 calls GCL 2559,
which enters native counter scene 2146 through entrance 7. GCL 2133 loads
map `D20D`, tileset `C914`, HP geometry `94F9`, and terrain overlay
`proc_894(0x78E3, 4)`. GCL 2134 places the right booth at world (1024, 768).
Its interaction calls 2135, which selects entrance 47. GCL 2152 then opens
scene 2147. That scene runs its own startup procedures and creates Solar Bank
through key `7F5E` (081BC27C), instance `FFA9`, greeting 1325, and exit
procedure 2150. Return to the counter uses entrance 48, at world (1152, 896).

After the opening animation, A enters amount selection. A 25-poll Right hold
sets four increments from wallet to bank, followed by A to commit the change.
The reviewed input polls are zero-based.

| Poll | Scene | Wallet | Bank | Outcome |
| ---: | ---: | ---: | ---: | --- |
| 2239 | 2147 | 960 | 4137 | The edited amount is awaiting confirmation. |
| 2248 | 2147 | 956 | 4141 | The game state contains the committed amounts. |
| 2468 | 2146 | 956 | 4141 | The player is back at the counter and the deposit persists. |

The fixed `solar-bank-v1` observer samples `gGameState` presence, scene, and
the fields written by SolarBank_UpdateTransferInput (081BB904) at offsets
`0x77C` and `0x7B0`. The existing bank smoke checks a panel task and idle
survival. This recipe exercises amount entry, digit refresh, transfer,
confirmation and destruction through the native scene, along with the
counter's native TerrainOverlay (catalog E28B).

The ledger's `portcov-v3` comparator agreed from boot through poll 2468. The
scene observer separately checked all three rows in fresh port and ROM runs.
Run both checks when integrating the recipe. The additional observer uses the
same private battery and controller schedule.

```sh
build/venv/bin/python tools/portcov/rebuild.py -j2 --only '^auto/solar-bank-deposit$'
node tools/portcov/verify-scene-outcome.mjs tools/portcov/recipes/solar-bank-deposit.json build/port/game/game-blocks.wasm
```

### Cancellation and withdrawal

[Recipe](../tools/portcov/recipes/solar-bank-withdrawal.json) opens the
same native booth, holds Left through all three repeat stages, and
cancels the preview with B. It reopens amount entry and confirms a
282-unit withdrawal. A 149-poll hold exercises the per-frame ten-unit
increments after the first two repeat stages.

| Poll | Scene | Wallet | Bank |
| ---: | ---: | ---: | ---: |
| 2198 | 2147 | 960 | 4137 |
| 2391 | 2147 | 960 | 4137 |
| 2435 | 2147 | 960 | 4137 |
| 2641 | 2147 | 1242 | 3855 |
| 2931 | 2146 | 1242 | 3855 |

Both engines agree through poll 2931 and verify all five observations.
The combined wallet and bank balance stays at 5097.

## Dark Loan

[Recipe](../tools/portcov/recipes/dark-loan-borrow.json) uses the same checkpoint
and town entry. The left booth at world (768, 1024) runs GCL 2136 and selects
entrance 49. GCL 2152 enters scene 2148, which creates Dark Loan through key
`E9D3` (081BD814), instance `A700`, confirm procedure 980, and exit procedure
2151. The panel loads map resource `C091:8544`, palette data `92B3:02E9`,
and widget resources `CB05:32BA` and `CB05:530D`. Exit returns through
entrance 50 to world (896, 1152) in scene 2146.

After A enters adjustment, the recording holds Left for twelve polls.
Confirmation gives twelve energy and adds 108 to each of the two loan totals
written by DarkLoan_UpdateAdjustment (081BCCD4). The `dark-loan-v1` observer
reads the saved energy field at `0x2C` and the recorded totals at `0x50C`
and `0x51C`. The names of the totals are provisional.

| Poll | Scene | Energy | Loan balance | Loan total |
| ---: | ---: | ---: | ---: | ---: |
| 2404 | 2148 | 282 | 0 | 0 |
| 2421 | 2148 | 294 | 108 | 108 |
| 2981 | 2146 | 294 | 108 | 108 |

Both the full `portcov-v3` interval and all three outcome samples passed
against the original ROM. The catalog smoke case injected the panel, so this
movie supplies its native caller, resource loading, adjustment, and exit.

## Nidhoggr encounter

[Recipe](../tools/portcov/recipes/nidhoggr-contact.json) continues bank `0045`
into scene 4906 at story 143, entrance 48. Its stage loads map `6F19`,
tileset `82E5`, and HP geometry `B16A` through GCL 4903. The entrance in
GCL 4907 registers a native event for 4910, which calls 4909 and creates
key `B06E`, instance `7C3A`. The procedure calculates the boss's parameters
from the game's difficulty and sends its first battle message.

The recording keeps the player at the entrance and lets the boss start its
attack cycles. The two engines agreed through poll 2408. The v3 projection
identified the same boss and part HP values at the first hit and closing poll.
The outcome checker verifies the player's life and the boss's 6609 HP at
the following polls in both capture files.

| Poll | Scene | Player life |
| ---: | ---: | ---: |
| 1932 | 4906 | 320 |
| 1933 | 4906 | 274 |
| 2195 | 4906 | 228 |
| 2373 | 4906 | 218 |
| 2408 | 4906 | 218 |

The paired trace includes Nidhoggr_CreateFallingAttackTrail,
Nidhoggr_CreateFallingAttackEffect, and Nidhoggr_OnEffectCollision (0818F66C).
Use this recording for incoming damage and keep outgoing damage and later
phases as separate outcomes. The observer rejected a changed Solar Bank
final amount and a copy of that recipe with its closing poll removed.

### Solar Gun hit on Nidhoggr's tail

[Recipe](../tools/portcov/recipes/nidhoggr-solar-gun-tail-hit.json) continues
the same battery and uses Select+R to equip the Solar Gun. It approaches
the arena gap along the X axis and shoots across it from roughly
(3882, 256, 2847). The paired entries include
`Player_SpawnSelectedAttackProjectile`, `Nidhoggr_ReceivePartContact`,
and `DamageNumberDisplay_Show`.

| Poll | Player life | Boss HP | Tail HP |
| ---: | ---: | ---: | ---: |
| 1688 | 320 | 6609 | 291 |
| 2098 | 274 | 6609 | 291 |
| 2123 | 274 | 6547 | 229 |

The strict replay and all three outcomes agree through poll 2123.
The outcome checks the full eleven-value part HP array. A changed
expected tail HP fails the check at the closing poll.

## Ratatosk's first hit

[Recipe](../tools/portcov/recipes/ratatosk-first-hit.json) boots ordinary
checkpoint 0065 in scene 5965 at story 170. GCL 5951 loads the arena resources
`8306`, `5424`, and `1365`. GCL 5968 creates Ratatosk through registry key
`1E93` (081FB788), with difficulty-derived combat parameters. The checkpoint
label says “After Ratatosk” and its loaded scene begins with a live encounter.

The player holds Up for 65 polls from (2048, 512, 2816), then presses B.
The `portcov-v3` capture records the boss associated with destroy callback
081FAD74. The controller replay reached a 119-point hit and the player
survived with 312 life.

| Poll | Scene | Player life | Ratatosk HP |
| ---: | ---: | ---: | ---: |
| 1688 | 5965 | 372 | 4040 |
| 1753 | 5965 | 342 | 4040 |
| 1779 | 5965 | 312 | 3921 |

The v3 comparator matched all polls through 1779. The boss outcome checker
requires one actor of the named type in each reviewed sample and rejects an
altered final HP. Use the same checker for both boss recipes after the v3
ledger rerun.

```sh
build/venv/bin/python tools/portcov/rebuild.py -j2 --only '^auto/(nidhoggr-contact|ratatosk-first-hit)$'
node tools/portcov/check-projection-outcome.mjs tools/portcov/recipes/nidhoggr-contact.json build/portcov/runs/auto/nidhoggr-contact/rom
node tools/portcov/check-projection-outcome.mjs tools/portcov/recipes/ratatosk-first-hit.json build/portcov/runs/auto/ratatosk-first-hit/rom
```

## Hresvelgr's first exchange

[Recipe](../tools/portcov/recipes/hresvelgr-first-exchange.json) boots ordinary
checkpoint 0023 at story 82, scene 3588 and entrance 47. Scene 3588 loads arena
resources `74F4`, `3343`, and `2488`. GCL 12942 creates key `C077` with
difficulty-scaled HP and attack parameters. The recording walks toward the
boss and fires the checkpoint's equipped Solar Gun. Two shots each lower
Hresvelgr's HP by two. The player then takes a 20-point hit.

| Poll | Scene | Player life | Hresvelgr HP |
| ---: | ---: | ---: | ---: |
| 1716 | 3588 | 145 | 1019 |
| 1748 | 3588 | 145 | 1017 |
| 1780 | 3588 | 145 | 1015 |
| 1852 | 3588 | 125 | 1015 |

The v3 comparator and outcome checker passed through poll 1852. The
projection identifies Hresvelgr by destroy callback 081A2C3C. The paired
trace includes Hresvelgr_OnShotCollision (081A349C) and
Hresvelgr_ApplyContactDamage (081A1EFC).

## Bronze Armor contact

[Recipe](../tools/portcov/recipes/bronze-armor-contact.json) starts from
checkpoint 0004 in scene 2799 at story 23. It uses a fixed bright sensor
reading of 0 during the Sun Stand tutorial. After advancing the tutorial
dialogue, the recording walks through CD23 to scene 2803, entrance 57.
GCL 2802 loads arena map `5E57`, tileset `61D9`, and HP geometry `8A1B`.
At this story value, GCL 2806 calls 1628 to create Armor through registry
key `E043` (0818C674), instance `BF83`. The room event activates it through
GCL 2808. The existing checkpoint in scene 2803 starts at story 24, after
that activation path.

| Poll | Scene | Player life | Bronze Armor HP |
| ---: | ---: | ---: | ---: |
| 4255 | 2803 | 98 | 360 |
| 4441 | 2803 | 83 | 360 |
| 4705 | 2803 | 69 | 360 |

The v3 comparator and outcome checker agreed through poll 4705. The
observer identifies the one live Bronze Armor task by the v3 type
`0x80000000`. The recording witnesses native activation and incoming
damage. Armor retains its starting HP through the closing poll.

## Vanargand's opening attacks and player defeat

[Recipe](../tools/portcov/recipes/vanargand-player-defeat.json) boots ordinary
checkpoint 0082 in scene 6165 at story 187. Scene 6165 calls GCL 13052, which
creates `7C56` with combat mode 1, difficulty-scaled life and attacks, and
its own stage callbacks. GCL 6158 loads the arena through resource
`A96A` and palette `454B`. The recording remains at the starting position
until Vanargand's attack cycle knocks the player back and exhausts their life.

| Poll | Scene | Player life | Vanargand HP |
| ---: | ---: | ---: | ---: |
| 1688 | 6165 | 460 | 8004 |
| 1808 | 6165 | 384 | 8004 |
| 2168 | 6165 | 349 | 8004 |
| 2648 | 6165 | 0 | 8004 |

The v3 projection identifies the composite boss by destroy callback 081ADD9C.
Both replays complete through the zero-life sample, which is the reviewed
end of the interval. The recipe targets the boss's incoming damage sequence
and player defeat.

## Nidhoggr duel approach

[Recipe](../tools/portcov/recipes/nidhoggr-duel-approach.json) starts from
ordinary checkpoint 0046 at scene 4915, story 144, and entrance 57. GCL
4912 loads map `9695`, tileset `455D`, and HP geometry `B97A`. The
scene’s entrance script schedules GCL 4918, which creates `917F` with
the room’s own difficulty-scaled attacks and grid setup. The recorded
approach moves toward the boss and takes damage from the encounter.

| Poll | Scene | Player life | Nidhoggr duel HP |
| ---: | ---: | ---: | ---: |
| 1688 | 4915 | 305 | 1198 |
| 1740 | 4915 | 290 | 1198 |
| 1998 | 4915 | 256 | 1198 |

Both engines match through poll 1998. The closing sample has the player
at world (2944, 256, 2871) and one live duel actor identified by destroy
callback 0802BF88.

## Lifeless Town floor switch press and release

[Recipe](../tools/portcov/recipes/lifeless-town-floor-switches.json) starts
from ordinary checkpoint 0010 in scene 3091 at story 43. It backtracks
through scene 3035 and enters scene 3043 by CD24. GCL 3042 loads map
`CF05`, tileset `48E4`, HP geometry `6B79`, and the room overlay.
GCL 3045 creates its display track manager and calls 1166 twice to create
`AB8E` (0810067C) with sprite `B0BC`. The plates are instances `FFBD`
and `FFBE`, recorded in that creation order. GCL 3046 and 3047 set the
two local flags on press. GCL 3048 and 3049 clear them on release.

The controller recording steps onto the first plate, steps onto the
second, then moves off both. The observer requires the native manager
and both named slots. It reads the plate states and the script locals
that respond to the presses.

| Poll | First plate | Second plate |
| ---: | --- | --- |
| 2182 | Released | Released |
| 2242 | Pressed | Released |
| 2309 | Released | Pressed |
| 2377 | Released | Released |

The v3 projection and the named switch observer both passed through poll
2377. The recording exercises the native switch parents, resources, and
callbacks. The simultaneous two-plate shutter condition is a separate
outcome.

## Coffin Bike coach opens Custom

[Recipe](../tools/portcov/recipes/coffin-bike-coach-custom.json) boots
checkpoint 0000 in scene 2201, story 64, and entrance 49. GCL 2153 loads
map `6779`, tileset `826B`, and HP geometry `A509`. GCL 2178 creates
the room actor manager and places the coach through procedure 8796 and
registry key `8EA3`. The actual coach position is (1152, 256, 896).
The recording faces the coach from (1222, 256, 966) and starts GCL 2179.

The coach presents the Custom option. A dispatches GCL 2183, which writes
choice 2 and entrance 50. The room routes that choice into scene 2202.
Procedure 1777 creates the modifier panel through `893C` (08042158).
The recording visits the selection list and closes the panel. GCL 2207
brings the player back to the coach.

| Poll | Scene | Pending choice | Outcome |
| ---: | ---: | ---: | --- |
| 1843 | 2201 | 0 | Coach selection is awaiting input. |
| 1853 | 2201 | 2 | The Custom selection is pending transition. |
| 1983 | 2202 | 0 | The customization panel is open. |
| 2313 | 2201 | 0 | The player has returned to the coach. |

Both engines matched the full v3 interval and all four reviewed samples.
The case exercises the native NPC, Custom menu loading, input handling,
and the return script.

## San Miguel Storage transfer

[Recipe](../tools/portcov/recipes/san-miguel-storage-transfer.json) starts
from ordinary checkpoint 0066 with a fixed 21:00 UTC clock and raw sensor
232. The evening branch of GCL 1783 selects house mode 4 in GCL 2488.
The same room at noon offered the cat interaction. The controller selects
the house on the town map and approaches the counter at (1536, 768).
Its native GCL 2499 selection invokes 2493, which sets the local storage
choice to 1. GCL 2549 routes it to scene 2538.

Scene 2538 creates key `E02E` through Storage_Create (081BFF88). The
panel loads background `C091:A597`, display data `92B3:081B`, and
widget resources `CB05:5D04` and `CB05:530D`. A enters transfer mode
and selects the first carried item. A second press on that selection
uses the first empty opposing slot. Two B presses return to the house
through GCL 2532.

| Poll | Scene | Carried slot 0 | Stored slot 23 |
| ---: | ---: | ---: | ---: |
| 2122 | 2537 | 4 | Empty |
| 2478 | 2538 | 4 | Empty |
| 2565 | 2538 | Empty | 4 |
| 2829 | 2537 | Empty | 4 |

The observer reads signed item IDs at game-state offsets `0xA0` and
`0xCE`. Both engines passed the full v3 interval and matched the four
reviewed samples. This case exercises the panel's original inputs, item
swap, and return script.

## San Miguel daytime conversation with Kuro

[Recipe](../tools/portcov/recipes/san-miguel-kuro-conversation.json) uses
checkpoint 0066 at 12:00 UTC. In scene 2537, GCL 2488 selects house mode 2
and calls 1790, which creates Kuro through key `D774`
(Kuro_CreateTagZeroFromScript, 081D2D1C). The player approaches the
talk point from the counter and opens GCL 2509. Its first conversation
runs the 60-frame delay before setting local flag `0xFF.5` and returning
Kuro to town mode through GCL 1816. The second conversation takes the
shorter delay and keeps the local flag set. B dismisses both prompts.

The two engines matched the full v3 interval through poll 2536. The
paired entries include Kuro's creation, mode 20 and 21 handlers, and
the state and palette tick. The `san-miguel-kuro-v1` observer checks house
mode 2 and the transition from a clear flag at poll 2000 to a set flag
at 2146. It checks that the flag persists through both dismissals and
the second prompt.

## Octopus grab and release

[Recipe](../tools/portcov/recipes/octopus-grab-release.json) boots
checkpoint 0044 in scene 4855, the third ship's helm room. GCL 4853
loads resources `B92D`, `C786`, and `9F49`. GCL 4854 calls 1584
with route indices 0 through 2. The nested callback runs GCL 1585 for
each route and creates three Octopuses through registry key `3F99`.

The player walks toward instance `DC98`, waits inside its attack
range, then moves away. The paired entries include
Octopus_UpdateCaptureAttack, Octopus_UpdateHold,
Octopus_ThrowCapturedTarget, and Octopus_ReleaseCapturedTarget. The
reviewed observations check the player's elevation and life and require
one room actor with the named identifier and 266 HP.

| Poll | Player position | Player life |
| ---: | --- | ---: |
| 1784 | (2322, 512, 2944) | 320 |
| 1904 | (2546, 762, 3232) | 257 |
| 2096 | (2432, 512, 3200) | 143 |
| 2186 | (2432, 512, 2649) | 127 |

The v3 replays match through poll 2186. The observer uses positions
sampled at input poll entry. An altered closing actor ID failed the
observer. The existing Ratatosk outcome passed with the same checker.

## Lifeless Town Skeleton contact

[Recipe](../tools/portcov/recipes/lifeless-town-skeleton-contact.json)
starts from checkpoint 0009. It advances the entrance lesson in scene
2961 and walks through scene 2969 to 2973. GCL 2972 loads map
`37E4`, tileset `2F72`, and HP geometry `6927`. GCL 2976 spawns two
Skeletons through 1509 and 1510 with distinct patrol routes.

After dismissing the scene's tutorial, the player takes the southern
passage and approaches Skeleton `114E`. The paired replay enters
Skeleton_OnAttackCollision. Player life drops from 118 at poll 5067
to 109 at the closing poll 5394. The named room actor retains 123 HP.
Both engines agree from boot and match all three reviewed outcomes.
The direct scene 2744 checkpoint was past the story-gated spawn for
the solo lesson, so the encounter uses the ordinary Lifeless Town route.

## Otenko's tutorial from Options

[Recipe](../tools/portcov/recipes/options-tutorial-otenko.json) opens the
ordinary title menu with checkpoint 0000 installed. It chooses Options,
selects the tutorial row, and advances four choices to reach chapter 6.
GCL 1480 establishes the Options demo source and GCL 1474 invokes 1482,
which creates `8AAB` and configures controller actor `9D13` through
key `5B01`. GCL 1484 and 1485 start two animation phases. A cancels
the chapter and GCL 1478 returns to Options. B then returns to the title.

The v3 replays match through poll 2546. The named outcome checks that
the controller is absent before selection, present at the three
chapter samples, and absent again at polls 2304 and 2546. The paired
entries include initialization, animation dispatch, resource lifetime
checks, and destruction. The outcome records controller presence so
allocated memory addresses can differ.

## Trinity after the Count

[Recipe](../tools/portcov/recipes/lifeless-town-trinity-after-count.json)
uses checkpoint 0014, story 55, in scene 3254. GCL 3257 places
Trinity as kind 27, instance `F1C1`, with initial behavior 8 through
registry key `8EA3`. The paired replay reaches
MessageActor_WaitForState4A and StoryCharacter_StartAndMaybeFinishAnim
in the two story character dispatch tables.

The player advances the opening dialogue and approaches Trinity. GCL
3259 toggles its conversation flag on the first and second prompts.
The second prompt advances to GCL 3260. Both engines agree on the
opening sequence step and return to idle, then on the conversation
flag setting at poll 3596 and clearing at poll 3826. The final
dismissal and closing state match through poll 4018.

## San Miguel Weapon Shop transactions

[Recipe](../tools/portcov/recipes/san-miguel-weapon-shop-transactions.json)
uses checkpoint 0066. The town map calls GCL 2555 to open scene 1928.
The counter's native choice enters 1929, where GCL 1926 creates the
category-0 Weapon Shop through `744F`. The Accessory Shop in scene
2053 uses category 2. The equipment branches run in the Weapon Shop.

The player selects the organize mode, swaps equipment kinds 3 and 6
between slots 0 and 5, then purchases catalog kind 0 into slot 6.
The saved shop balance drops from 4137 to 4037. The player sells that
purchase for 80 and then discards the item in slot 0. The paired entries
include Shop_BeginEquipmentSwapPair, Shop_BeginEquipmentCatalogMove,
Shop_BeginEquipmentSpecialMove, and Shop_BeginEquipmentRemoveMove.
The engines verify all three slots and the final balance of 4117
after the return to scene 1928 through closing poll 4234.

## San Miguel forge result

[Recipe](../tools/portcov/recipes/san-miguel-forge-result.json) starts
with checkpoint 0066 and selects the smith from the town map. The
smith's prompt enters scene 2127. GCL 2118 and 2120 carry the two
selections through to scene 2128. GCL 2123 passes equipment slot 0
and consumable slot 4 to native result task key `F024`.

The recording plays the tracking and timed-press stages, lets the
timer expire, and dismisses the smith's result dialogue. GCL 2124
reports 21 close presses and 138 misses and increments the saved
forge count from 16 to 17. The first equipment slot's condition
changes from 1000 to 250. The result persists on return to scene
2126 through poll 7621. Both engines agree on the full interval
and the six reviewed observations.

## San Miguel forge tutorial

[Recipe](../tools/portcov/recipes/san-miguel-forge-tutorial.json) uses
checkpoint 0066 to enter the smith's. It approaches the side counter
at (512, 1280), chooses the lower-right option, and runs GCL 2111.
The selection sets entrance 47 and GCL 2132 starts scene 2129. That
scene creates tutorial key `EF6F` with its native message table and
GCL 2125 as the completion callback.

The recording advances the prompts and lets the movement, tracking,
and timing demonstrations finish. The paired entries include
ResultTutorial_SlideMarkerIn, ResultTutorial_BlinkPlayer,
ResultTutorial_BlinkTarget, and ResultTutorial_MovePlayer. The
observer verifies scene 2129 with entrance 47 during the lesson and
the return to scene 2126 with entrance 48 at closing poll 6133.

## Vanargand Head's departure

[Recipe](../tools/portcov/recipes/vanargand-head-departure.json) uses
ordinary checkpoint 0072, part three of the ending. In scene 6323,
GCL 6325 calls 6314 and creates the native head through `5856`.
Advancing the dialogue dispatches GCL 6336 and loads scene 6587
through entrance 58. That scene creates a new head and begins
the attack prompt through GCL 6590.

The player uses B to hit the head ten times. Its 1000 HP reaches zero
at the reviewed poll 7055. GCL 6591 then schedules the shaking
departure, reaching VanargandHead_UpdateShakingDeparture before
the closing poll 7803. Both engines match the full interval and all
five outcomes. The cinematic opening checks the head while the
player is absent. The other samples require a live player with
460 life and identify the head by destroy callback 081F1BF8.

## Carmilla in Lost Paradise

[Recipe](../tools/portcov/recipes/lost-paradise-carmilla-meeting.json)
boots checkpoint 0069 at story 184 in scene 6138. GCL 6140 places
Carmilla as kind 9, instance `24F3`. The player takes the eastern
staircase and turns back from the lower landing. Entering trap
`CCBB` at height 1792 invokes GCL 6071 and starts GCL 6048.

The recording advances the entire dialogue. The paired entries include
StoryCharacter_StartKind9Or10Animation4,
StoryCharacter_StartKind9Or10Animation2, and
StoryCharacter_StartKind9Animation6Then5. The two engines agree on
the cutscene steps, return to step zero, and the story advance from
184 to 185 through the closing poll 4751.

## Earth Armor's first exchange

[Recipe](../tools/portcov/recipes/earth-armor-first-exchange.json)
boots checkpoint 0021 at story 75 and entrance 97. Despite the save's
“After Earth Armor” label, GCL 3461 selects the encounter through 3463
and places type 2 Armor as instance `AE1D`. GCL 3464 and 3465 run
the intro and release its attack phase.

The player approaches on the same axis and lands a hit with B.
The paired projection records Earth Armor at 836 HP before the
hit and 812 HP afterward. The player then takes return damage
and closes at 152 life. Both engines match the full interval
and the four reviewed observations through poll 2344.

## San Miguel Monster Book transitions

[Recipe](../tools/portcov/recipes/san-miguel-monster-book-transitions.json)
uses checkpoint 0066, which has entries 13, 65, and 71 unlocked. The
town map opens the guild in scene 2293. The player faces its left
counter from world (592, 256, 2079) along the X axis. Prompt `BC4A`
invokes GCL 2278 and enters native Monster Book scene 2294, which
creates registry key `34EA`.

The recording opens entry 13 for the chain display, entry 65 for
wobble, and entry 71 for blink. Both engines reach
PaletteTransition_InitializeChainDisplays, sub_081D3C90,
PaletteTransition_UpdateWobble, and PaletteTransition_UpdateBlink.
The scene observer checks entry into the book and the return to the
guild at entrance 47. The v3 projection and outcome observations
match through poll 3593.

## Ratatosk's moving exchange

[Recipe](../tools/portcov/recipes/ratatosk-moving-exchange.json) builds
on the first-hit route from bank 0065. It fixes the raw sensor at 0 and
follows Ratatosk around the arena with controller movements and timed
attacks. Both engines reach the timed attack, projectile volley,
player orbit attack, and body collision handlers. The first-hit recipe
closes before those events.

| Poll | Player life | Ratatosk HP |
| ---: | ---: | ---: |
| 1753 | 342 | 4040 |
| 1779 | 312 | 3921 |
| 2035 | 253 | 3549 |
| 2851 | 75 | 3073 |
| 3499 | 0 | 2835 |

The full v3 interval and all five observations agree through the
player's defeat at poll 3499.

## Sabata's dream and the timed Vanargand fight

[Recipe](../tools/portcov/recipes/sabata-dream-vanargand-timeout.json) uses
the New Game title option with bank 0001. It declines the password prompt,
accepts the default name, and holds B to advance the opening dialogue.
This enters scene 6554 through entrance 58. Continuing the existing
battery enters at 59 after the fight. The cutscene selects entrance 47
through GCL 6556, and GCL 6557 creates the active Vanargand with 30000 HP.

The player approaches and attacks, takes return damage, and survives
until the scripted timeout. Both engines reach
`Vanargand_UpdateChargeSequence`, `Vanargand_UpdateSweepingProjectileAttack`,
`VanargandPair_UpdateTimedExit`, and `VanargandPair_ApplyPairTransition`.
The post-fight entrance 59 resets the player's life to 170 and starts
Ratatosk's scripted mode at 2000 HP. Both engines reach
`Ratatosk_UpdateScriptedMode`, `Ratatosk_InitWideBodyCollider`, and
`Ratatosk_UpdateSunOrbPlayerTransfer`.

| Poll | Actor | Actor HP | Player life |
| ---: | --- | ---: | ---: |
| 6560 | Cinematic Vanargand | 1000 | 170 |
| 8060 | Fighting Vanargand | 30000 | 170 |
| 8267 | Fighting Vanargand | 30000 | 168 |
| 9862 | Fighting Vanargand | 30000 | 150 |
| 10312 | Scripted Ratatosk | 2000 | 170 |

The full strict comparison and all five observations agree through
poll 10312.

## Otenko's Best Ending departure

[Recipe](../tools/portcov/recipes/best-ending-otenko-departure.json) uses
checkpoint 0085, labeled Best Ending Part 4. It continues to scene 6612
at entrance 58. GCL 6615 creates Otenko instance `9CFE` through key
`BB34`. Holding B advances the dialogue into Otenko's departure. The
paired trace reaches `Otenko_CreateFromScript`, `Otenko_UpdateAnimation21`,
`Otenko_UpdateAnimation27`, and `Otenko_UpdateDescendingDash`.

GCL 6614 sets bit 1 of the field at game-state offset `0x75E` and
transitions to scene 6616. The named observer reads the low four
flags at that offset.

| Poll | Scene | Entrance | Story | Ending flags |
| ---: | ---: | ---: | ---: | ---: |
| 1688 | 6612 | 58 | 192 | 0 |
| 3928 | 6612 | 58 | 192 | 0 |
| 4087 | 6616 | 57 | 193 | 2 |

The full strict comparison and all three reviewed observations agree
through poll 4087.

## Dual Armor's charge exchange

[Recipe](../tools/portcov/recipes/dual-armor-charge-exchange.json) starts
at checkpoint 0062 in scene 5931, story 168. The player goes around the
entrance door and reaches CD23 at the southwest edge. Its story branch
enters scene 5846 at entrance 97. GCL 5843 calls 1638, which creates
Armor type 12 through registry key `E043`.

The controller advances the introduction, follows Dual Armor, and
repeats close-range attacks. Both engines reach `Armor_UpdateRunMotion`,
`Armor_UpdateFacingAction25`, `Armor_UpdatePrimaryBehaviorByFlag`, and
`Armor_UpdateContactBoost` during the exchange.

| Poll | Player life | Dual Armor HP |
| ---: | ---: | ---: |
| 2348 | 334 | 2256 |
| 3115 | 307 | 2137 |
| 3819 | 235 | 1484 |
| 4063 | 217 | 1306 |
| 4171 | 208 | 1306 |

Both engines match all polls through 4171. The recording ends in the
later charge cycle. Continued pursuit and a Solar Gun interception
trial left the boss at 1306 HP. A defeat witness needs an attack that
lands during that cycle.

## Trinity's warning during the Hresvelgr fight

[Recipe](../tools/portcov/recipes/hresvelgr-trinity-warning.json)
continues checkpoint 0023 into scene 3588. GCL 3588 creates the native
escort target at (3000, 512, 2700) with instance `7351`. The player
waits for the first attack on Trinity and holds B to advance her warning.
GCL 3596 counts damage events, 3597 interrupts combat for the first one,
and 3599 clears the warning so combat can resume. The second hit
increments the count without reopening the cutscene.

| Poll | Trinity hits | Warning active |
| ---: | ---: | ---: |
| 2248 | 0 | 0 |
| 2528 | 1 | 64 |
| 2668 | 1 | 0 |
| 4208 | 2 | 0 |

The strict replay agrees through poll 4208 and the named observer
matches all four observations. The paired entries include
`Hresvelgr_UpdateRecoilBurstPhase`, `Hresvelgr_UpdateRecoveryPhase`,
and `Hresvelgr_PlayNearestPointTravel`.

## Opening Solar Gun hits in the Nidhoggr duel

[Recipe](../tools/portcov/recipes/nidhoggr-duel-opening-shots.json) uses
checkpoint 0046 and native scene 4915 at entrance 48. After GCL 4918
creates `917F`, the recording equips the Solar Gun with Select+R while
the player is still at the entrance. It fires along the Z axis before
the grid hazards activate the shield. Later attempts tested from
closer positions after the shield was active and found the damage
collider disabled.

| Poll | Player life | Duel boss HP |
| ---: | ---: | ---: |
| 1489 | 320 | 1198 |
| 1545 | 320 | 1136 |
| 1573 | 320 | 1074 |
| 1601 | 305 | 1074 |

Both engines agree through poll 1601 and verify all four observations.
The paired trace reaches `NidhoggrDuel_OnDamageCollision`,
`NidhoggrDuel_ApplyPendingDamage`, and
`NidhoggrDuel_TryStartDamageReaction`.

## Kuro receives the Pile Parts

[Recipe](../tools/portcov/recipes/san-miguel-kuro-pile-parts.json)
continues from checkpoint 0036 in San Miguel, after White Forest.
The player selects the house on the town map. Scene 2537 calls
GCL 2548, which consumes the Pile Parts (item 48) and starts GCL
2446. Holding B advances the dialogue. Procedure 2446 invokes
key `5F70` for `ScriptActor_StandDiagonalBFromScript`. Both engines
execute `PlayerCue_UpdateStandDiagonalB`.

| Poll | Scene | Cutscene step | Third valuables slot |
| ---: | ---: | ---: | ---: |
| 1688 | 2553 | 0 | 48 |
| 1948 | 2537 | 1 | -1 |
| 2368 | 2537 | 4 | -1 |
| 2508 | 2537 | 7 | -1 |
| 3628 | 2537 | 0 | -1 |

Both engines agree through poll 3628 and match all five reviewed
observations. The slot stays empty after the cutscene returns to idle.

## Cloud Armor's defeat

[Recipe](../tools/portcov/recipes/cloud-armor-defeat.json) uses
checkpoint 0060 at scene 5524, entrance 97. That entrance runs
GCL 5519 and creates Cloud Armor as type 4. The recording follows
Cloud Armor around the room, lands sword hits, and waits through
its death sequence and actor removal.

| Poll | Player life | Cloud Armor HP |
| ---: | ---: | ---: |
| 1688 | 380 | 1920 |
| 2122 | 366 | 1801 |
| 3350 | 296 | 377 |
| 3842 | 260 | 0 |
| 4102 | 260 | Actor removed |

Both engines reach `Armor_UpdateWalkFast`, `Armor_UpdateStrafeFaster`,
`Armor_UpdateDefeatSequence`, `Armor_FinalizeDefeat`, and
`Armor_UpdateDeathSequence`. The strict replay and five outcomes agree
through poll 4102. The outcome observer checks both zero HP and the
later removal. An expectation of absence while the actor is active
fails the check.

## Credits through the new-cycle save

[Recipe](../tools/portcov/recipes/credits-new-cycle.json) starts with
the ordinary credits checkpoint 0086. The player advances the ending
dialogue, closes the results and password displays with Start, then
accepts the save prompt. GCL 6629 calls 543 to advance the clear
count and set up the next cycle.

| Poll | Scene | Entrance | Story | Ending flags | Clear count |
| ---: | ---: | ---: | ---: | ---: | ---: |
| 1688 | 6595 | 57 | 192 | 0 | 0 |
| 11287 | 6616 | 57 | 193 | 2 | 0 |
| 14831 | 6623 | 57 | 193 | 2 | 0 |
| 14963 | 6551 | 57 | 1 | 2 | 1 |
| 15153 | 6551 | 57 | 1 | 2 | 1 |

Both engines match all polls and all five observations through 15153.
Their output batteries have a valid slot B with story 1, scene 6551,
and clear count 1. The bank-rate byte in the saved game state is 66 in
the port and 65 in the ROM, which also changes that region's two
checksums. The scene observer checks the ending and new-cycle fields.
The shorter clock probe and candidate regression check are recorded in
[the pending bank-rate case](../tools/portcov/pending_src_fixes/credits-solar-bank-rate.md).

## First visit to Kuro's house

[Recipe](../tools/portcov/recipes/san-miguel-first-house-visit.json)
continues checkpoint 0006 at story 30. The player holds B through
Kuro's introduction in GCL 2443. Scene 2542 opens the second name slot
through GCL 1775 and registry key `2687`. Start selects the End key,
and A confirms the default. GCL 2552 returns to the house through
entrance 62, where GCL 2445 advances and clears the remaining dialogue.

| Poll | Scene | Entrance | Cutscene step |
| ---: | ---: | ---: | ---: |
| 1688 | 2537 | 7 | 0 |
| 3218 | 2537 | 7 | 15 |
| 3958 | 2542 | 50 | 0 |
| 4264 | 2537 | 62 | 1 |
| 4564 | 2537 | 62 | 0 |

Both engines match all polls through 4564 and verify the five
observations. The paired entries include `Kuro_UpdateMode21`,
`SceneCharacter_StartTimedState18`, and the name-entry lifecycle.

## Storage guards the equipped sword

[Recipe](../tools/portcov/recipes/san-miguel-storage-equipment.json)
uses the same scene 2538 route and evening clock as the consumable
transfer. Two R presses select the equipment tab. The first transfer
puts the spare sword (ID 3) into the first stored slot. The second
attempt targets the equipped sword (ID 26) and is rejected. The player
cancels that attempt and moves the equipped sword into the now-empty
carried slot 0.

| Poll | Scene | Carried slot 0 | Carried slot 1 | Stored slot 0 | Equipped slot |
| ---: | ---: | ---: | ---: | ---: | ---: |
| 2445 | 2538 | 3 | 26 | 255 | 1 |
| 2584 | 2538 | 255 | 26 | 3 | 1 |
| 2712 | 2538 | 255 | 26 | 3 | 1 |
| 2913 | 2538 | 26 | 255 | 3 | 0 |
| 3192 | 2537 | 26 | 255 | 3 | 0 |

Both engines match all polls and all five outcomes through 3192. The
paired entries include `Storage_FindEquippedItemSlot`,
`MenuPanel_IsEntryAvailable`, and `Storage_BeginSwapTransition`.

## Hresvelgr's lift and arena arrival

[Recipe](../tools/portcov/recipes/hresvelgr-lift-arrival.json) starts from
checkpoint 0022 in scene 3569 at entrance 10. The checkpoint has already
raised the switch ramp. The player approaches the ramp from its east
side, walks onto the level-two island, and rides CD42 to scene 3583.
The arrival cutscene opens the arena and advances story to 82.

| Poll | Scene | Entrance | Story |
| ---: | ---: | ---: | ---: |
| 1688 | 3569 | 10 | 80 |
| 3210 | 3583 | 57 | 80 |
| 4510 | 3588 | 47 | 82 |

Both engines match the full v3 projection through poll 4510 and verify
the three observations. The paired entries include
`PlayerCue_BeginAcknowledgement`, `PlayerCue_WalkTo`, and
`Hresvelgr_Create`.

## Hresvelgr's Solar Roots

[Recipe](../tools/portcov/recipes/hresvelgr-solar-roots.json) equips the
Earth lens before taking the 0022 lift route. In the arena, the player
shoots the center root at (2432, 2432) and then the west root at
(2176, 3200). Three Earth hits reveal each root before its cooldown.

| Poll | West hits | West state | Center hits | Center state |
| ---: | ---: | ---: | ---: | ---: |
| 4546 | 0 | 0 | 0 | 0 |
| 4700 | 0 | 0 | 1 | 0 |
| 4738 | 0 | 0 | 3 | 1 |
| 4785 | 0 | 0 | 3 | 2 |
| 4955 | 3 | 1 | 3 | 2 |
| 4979 | 3 | 2 | 3 | 2 |

Both engines match the full v3 projection and all six observations
through poll 4979. Shared entries include
`SolarRoot_ApplyAnimationEvent`, `AnimatedMarker_BeginActive`,
`AnimatedMarker_RegisterOccupiedCell`, and
`SolarRoot_BeginCooldown`.

## White Forest releases Trinity

[Recipe](../tools/portcov/recipes/white-forest-trinity-wall.json)
takes checkpoint 0029 through the White Forest side rooms. The
player pauses the corridor hazard with a crate strike, uses the item
menu to heal, and collects the Bomber in scene 3923. A second heal
allows the player to leave with the frame. The pause menu equips the
Bomber and the energy-free Luna lens in scene 3931. The explosion
breaks Trinity's wall, advancing story to 98 and opening scene 3938.

| Poll | Scene | Entrance | Story | Frame slot 4 |
| ---: | ---: | ---: | ---: | ---: |
| 1683 | 3865 | 2 | 95 | 0 |
| 6664 | 3923 | 7 | 96 | 0 |
| 8584 | 3923 | 7 | 96 | 10 |
| 11174 | 3931 | 7 | 96 | 10 |
| 14056 | 3931 | 7 | 98 | 10 |
| 14252 | 3938 | 7 | 98 | 10 |

Frame slot 4 stores the frame ID plus one. Both engines match the
full v3 projection and all six observations through poll 14252. The
paired entries include `Player_SpawnSelectedAttackProjectile`,
`Boss_FinalExplosions`, `QuestBarrier_RequestBreakOnContact`, and
`QuestBarrier_EmitBreakParticles`.

## White Forest defeats Axe

[Recipe](../tools/portcov/recipes/white-forest-axe-defeat.json) starts
from checkpoint 0029 and follows the Bomber route through Trinity's
wall. It continues to the black wings and hound encounter at scene
3984 and collects the Frost lens. Three ice-block moves hold the
release switch in 3949. In 3955, Frost clears the fireball off the
bridge switch. The native cutscene advances story to 101 and opens
the route from 3972 to 3992 and 3998.

The player enters 3998 at entrance 97. Axe has 900 HP at the start
of both attempts. The first attempt ends in player defeat. Continuing
and crossing the door again restores the player to 165 life. The
second attempt defeats Axe with 124 player life left.

| Poll | Scene | Player life | Axe HP |
| ---: | ---: | ---: | ---: |
| 35904 | 3998 | 53 | 900 |
| 36479 | 3998 | 0 | 140 |
| 37104 | 3998 | 165 | 900 |
| 37584 | 3998 | 137 | 413 |
| 38100 | 3998 | 124 | -2 |

The reviewed actor is room type 12, ID CCFE. The signed `-2` is the
value in the defeated entry at the closing poll. Both engines match
the entire interval and all five reviewed outcomes. The paired
entries include `IceBoulder_ApplyContactDamage`,
`IceBoulder_UnregisterTerrain`, `Axe_Create`,
`Axe_OnBodyContact`, and `Axe_UpdateDefeat`.

## Ratatosk's defeat and arena exit

[Recipe](../tools/portcov/recipes/ratatosk-defeat.json) starts from
checkpoint 0065. The player follows Ratatosk with timed attacks, eats
a healing item after lowering the boss to 1692 HP, and wins with 57
life remaining. Ratatosk's defeat advances story to 171 and returns
the player to scene 5952 at entrance 58.

| Poll | Scene | Player life | Ratatosk HP |
| ---: | ---: | ---: | ---: |
| 1688 | 5965 | 372 | 4040 |
| 6308 | 5965 | 152 | 1692 |
| 6624 | 5965 | 213 | 1692 |
| 9915 | 5965 | 57 | 0 |
| 10815 | 5952 | 57 | Absent |

Both engines match the full v3 projection and five reviewed outcomes.
The paired entries include `Ratatosk_FindPointNearestPlayer`,
`Ratatosk_FindPointFarthestFromPosition`, `Ratatosk_ProcessDefeatState`,
`Ratatosk_UpdateDefeatSequence`, and `Ratatosk_Destroy`.

## Ratatosk's final Pile Driver

[Recipe](../tools/portcov/recipes/ratatosk-pile-driver.json) uses
checkpoint 0065 and the title Options menu. The player selects Solar
Sensor Setting and captures a shade baseline of 231 at raw 232, then
continues, defeats Ratatosk, and tells Otenko the sun is out. GCL 6183
starts the resource-index-4 panel in scene 6195 at story 172.
The raw sensor changes from 232 to 64 at frame 12805 as live play
begins in the panel. The player heals and fires at the rig and a
disabled generator while the active generators drain the coffin.

| Poll | Scene | Story | Resource index | Phase | Active generators | Darkness | Sun |
| ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 12785 | 6195 | 172 | 4 | 8 | 4 | 4000 | 0 |
| 13081 | 6195 | 172 | 4 | 10 | 4 | 3772 | 10 |
| 14109 | 6195 | 172 | 4 | 10 | 3 | 3175 | 10 |
| 18327 | 6195 | 172 | 4 | 10 | 3 | 936 | 10 |
| 20481 | 6195 | 172 | 4 | 10 | 2 | 149 | 10 |
| 21551 | 6195 | 172 | 4 | 14 | 2 | 0 | 10 |

Both engines match every v3 poll and all six named observations. The
paired entries include `PileDriver_InitScheduledAction`,
`PileDriver_TickHandleActionA`, `SceneEffect_CreateEntryTask`,
`LinkEffect_UpdateEndpoints`, `LinkEffect_UpdateSecondOrb`, and
`PileDriverRig_TickResourceDrain`. The scene observer replays the
recorded sensor change at the first input poll for its frame.

## Nidhoggr's first body-part defeat

[Recipe](../tools/portcov/recipes/nidhoggr-body-part-defeat.json)
continues the 0045 Solar Gun approach across the gap. The player
follows the moving target with directional input, uses healing items,
and lands shots on the tail and two body parts. The health entry
for collider 8 reaches zero and stays there while the boss remains
in the first phase. The first four part slots and the tail start
at 291 HP each. The two body-group counters stay at 1231.

| Poll | Player life | Boss HP | Collider 7 HP | Collider 8 HP | Tail HP |
| ---: | ---: | ---: | ---: | ---: | ---: |
| 1688 | 320 | 6609 | 291 | 291 | 291 |
| 2109 | 274 | 6547 | 291 | 291 | 229 |
| 7314 | 106 | 6175 | 105 | 167 | 167 |
| 9534 | 228 | 6113 | 43 | 167 | 167 |
| 9684 | 182 | 5989 | 43 | 43 | 167 |
| 9927 | 136 | 5946 | 43 | 0 | 167 |
| 10087 | 90 | 5946 | 43 | 0 | 167 |

Both engines match the full v3 interval and verify all seven outcomes.
The paired entries include `Nidhoggr_ChangeCompletedPartState`,
`Nidhoggr_HidePartWithExplosion`, and
`SceneAnimation_UpdateSlotSequenceEightHide`.

## Coordinator rerun

Use the v3 ledger revision and generate the private bank. Replay the
recipes with `tools/portcov/rebuild.py --only '^auto/(solar-bank-deposit|solar-bank-withdrawal|dark-loan-borrow|nidhoggr-contact|nidhoggr-solar-gun-tail-hit|nidhoggr-body-part-defeat|ratatosk-first-hit|ratatosk-defeat|ratatosk-pile-driver|hresvelgr-first-exchange|hresvelgr-lift-arrival|hresvelgr-solar-roots|bronze-armor-contact|vanargand-player-defeat|nidhoggr-duel-approach|lifeless-town-floor-switches|coffin-bike-coach-custom|san-miguel-storage-transfer|san-miguel-kuro-conversation|octopus-grab-release|lifeless-town-skeleton-contact|options-tutorial-otenko|lifeless-town-trinity-after-count|white-forest-trinity-wall|white-forest-axe-defeat|san-miguel-weapon-shop-transactions|san-miguel-forge-result|san-miguel-forge-tutorial|vanargand-head-departure|lost-paradise-carmilla-meeting|earth-armor-first-exchange|san-miguel-monster-book-transitions|ratatosk-moving-exchange|sabata-dream-vanargand-timeout|best-ending-otenko-departure|dual-armor-charge-exchange|hresvelgr-trinity-warning|nidhoggr-duel-opening-shots|san-miguel-kuro-pile-parts|cloud-armor-defeat|credits-new-cycle|san-miguel-first-house-visit|san-miguel-storage-equipment)$'`.
For finance, switches, the coach, Storage, Kuro, the Options tutorial,
Trinity, the Weapon Shop, both forge recipes, Carmilla, the Monster Book, and
Otenko's ending, Trinity's Hresvelgr warning, the Pile Parts return, and
the credits save, Kuro's first visit, the Storage equipment move, and
Hresvelgr's lift and Solar Roots, Trinity's White Forest wall, and Ratatosk's final Pile Driver, run
`verify-scene-outcome.mjs` on each recipe with the ledger's wasm. For the
seventeen boss recipes, Octopus, and Skeleton, run
`check-projection-outcome.mjs` with the recipe and its
`build/portcov/runs/auto/RECIPE/rom` directory. The reviewed outcomes
are stored in the recipe JSON.
