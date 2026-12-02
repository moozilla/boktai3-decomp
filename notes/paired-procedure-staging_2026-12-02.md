# Paired GCL procedure staging

Tags: #port #coverage #tooling #scripts

## Sealed Prison story advance

[The recipe](../tools/portcov/recipes/sealed-prison-advance-story.json)
boots the checkpoint 0002 battery obtained with `tools/assets/saves.py bank --make`.
It uses the first four buttons of the bank smoke movie, a fixed UTC clock
of 2025-11-13 12:00:00 and raw solar 232. Its scene is Sealed Prison 2698,
entrance 1. In that scene's script tree, procedure 2607 calls
`advance_story(4)` (875), then restores the HUD. The replay stages only
the scalar call, using its original argument. This witnesses the
story-state change. It does not run the parent's remaining commands.

At the first `TaskSystem_RunFrame` (0821A054) entry after input poll 1710,
both engines read scene 2698 and the same loaded procedure table at
08D5A860 (16,992 entries). They resolved 875 to 08DDAD91, entered
`Script_Call` (0821AD08) once with the word 4, and returned 0 with the
interpreter stacks balanced. The engines observed story 2 before staging
and story 4 at the closing poll 1730. Fresh command-omitted runs both
observed story 2 at the same closing poll. The result repeated from clean
processes.

The ROM harness passes the argument block on the live system stack and
executes the original dispatcher. The port uses its own compiled
dispatcher and the testbench argument scratch. Both restore the
interpreter cursor and result after the call. The movie's fixed per-poll
projection and the loaded table, packet, observed argument block and
return all agree independently. The integration tests also reject a
wrong input, changed actor HP, missing final ROM observation and wrong
command-omitted expectation.

## Nidhoggr ship arrival

[The ship recipe](../tools/portcov/recipes/nidhoggr-ship-arrival.json)
uses checkpoint 0045 in scene 4906, entrance 48, story 143. Procedure 4907
registers the entrance callback 4910. That callback runs 4909, which creates
Nidhoggr via the native registry, and selects the fight HUD. In a longer
unstaged port replay the callback and creator ran after poll 1413. The
recipe stages the callback after poll 1400, once the game has entered the
scene and created the player, then closes at poll 1412.

Both engines resolved 4910 to 08E3938B, dispatched it once and returned 0.
The paired entry set includes `Nidhoggr_Create` (0819783C). The stored
energy gauge's current and maximum values, read by
`Hud_DrawStoredEnergyGauge` (08164C40), changed from 73/6609 to 6609/6609
at poll 1401. The recipe compares the two gauge words at every poll from
1400 through the close, alongside the normal per-poll projection. The
command-omitted controls kept the gauge at 73/6609 through the close.
The full check repeated from fresh processes.

## Ratatosk dream arrival

[The dream recipe](../tools/portcov/recipes/ratatosk-dream-arrival.json)
uses checkpoint 0001 in scene 6554, entrance 59, story 1. Procedure 6542
starts the cutscene's actor sequence. In ordinary port playback that
sequence called the manager setup procedure 1675 after poll 1462 and
Ratatosk's placement procedure 1687 after poll 1464. The observed native
argument block for 1687 was `[1024, 1024, 4, 1, 0, 0, 0, 0]`. The first
four words are position, direction and intro flag. The remaining slots
are zero in the cutscene's argument frame.

The recipe calls 1687 after poll 1463, with the manager initialized and
the natural placement still pending. On both engines the scheduler
resolved packet 08DF33A3 and dispatched once with all eight words. The
call returned 0, and both engines entered `Ratatosk_Create` (081FB788).
At the close, poll 1464, the gauge read 2000/2000. Both command-omitted
runs kept it at 1000/1000 through that poll. The staged replay and control
repeated from fresh processes. Checkpoint 0065 was also tested as a
possible start. Its scene 5965 creates Ratatosk in the room setup pass,
so the dream offers a scheduler boundary with resources loaded before
the natural placement.

## Bronze Armor placement

[The placement recipe](../tools/portcov/recipes/bronze-armor-placement.json)
uses the post-fight checkpoint 0005 in scene 2803, entrance 57, story 24.
The original enemy setup procedure 2806 installs the encounter's count
state and calls procedure 1628 with
`[49027, 1408, 1024, 64, 860, 1148]` when story is below 24. The final
two values are GCL procedure IDs. Staging uses those words in the same
room after the native setup has completed. Story 24 keeps the ordinary
placement dormant in the omitted-command runs.

The first scheduler entry after poll 1400 resolved packet 08DF17BD and
dispatched 1628 once on each engine. Both returned 0 and entered
`Armor_Create` (0818C674). `SceneBody_AppendToRegistry` (082258AC)
publishes the body to the scene list. Both independent lists contained
one body with ID 49027, mode 4, at (1408, 256, 1024) from poll 1401
through the close at 1412. Both controls kept that body absent. The
comparison follows each engine's creation-ordered list and rejects
ambiguous identity or broken links. This interval witnesses placement
in the corridor. The player remains near the entrance during the replay.

A diagnostic changed only the ROM-side X coordinate from 1408 to 1409
at poll 1401. The supplemental comparison rejected the interval at that
poll while the ordinary projection still agreed.

## Replay time

A staged replay checks observations and records entry addresses in the
same traced ROM run. The independently booted control compares all
observations in check mode. In two interleaved Sealed Prison measurements
with the same wasm, harness and battery, there were four ROM processes
before and two afterward. The earlier runs took 14.14 and 17.29 seconds.
The revised runs took 5.16 and 7.94 seconds. The serialized ROM result,
including the entry list and outcome, was identical in all four runs.

## Nidhoggr interior arrival

[The interior recipe](../tools/portcov/recipes/nidhoggr-interior-arrival.json)
uses checkpoint 0046, scene 4915, entrance 48, story 144. Parent 4916
installs callback 4918 as this entrance's completion action. Natural
port playback ran it after poll 1429. Staging calls it once on each
engine after poll 1415, with the scene and player initialized. Both
engines resolve packet 08E3954B, return 0 and enter the original
`NidhoggrDuel_Create` (0802C620). At poll 1426 both gauges show
1198/1198, up from 0/1198. Both omitted-command controls stay at
0/1198 through the close. The run repeated from fresh processes.

## Pirate helm Skeleton placement

[The helm recipe](../tools/portcov/recipes/pirate-helm-skeleton.json)
uses checkpoint 0044 in scene 4855, entrance 7, story 139. Procedure
4854 places three Octopuses and, in enemy-count slot 1, calls
`1509(4952, 5, 2, 0, -3)` for a Skeleton. The checkpoint has the three
Octopuses and a live actor manager. The original conditional Skeleton
is absent at the staging poll.

Both engines dispatched those five words once after poll 1415, including
the signed value -3. The loaded packet was 08DEB71F and the return was 0.
Both entered `Skeleton_Create` (080C44AC). Body 4952 mode 4 appeared at
(2176, 512, 2944) at poll 1416 and stayed there through the close at 1426.
The per-poll actor projection also recorded the Skeleton at 332 HP after
the three ambient Octopuses. Both command-omitted controls kept the
Skeleton absent. The paired run and its control repeated from fresh
processes.

The high-ranked Sealed Prison start was tested first. In checkpoint
0003, scene 2744, after poll 1400, the original call to 1519 passes
`enemy_may_spawn` but `SceneActorRegistry_LinkActor` returns 0 and
`Skeleton_Init` returns -1. The room lacks the enemy registry manager
at that boundary. The helm keeps the genuine prerequisite in place.

## Lifeless Town Warp Circle

[The Warp Circle recipe](../tools/portcov/recipes/lifeless-town-warp-circle.json)
uses checkpoint 0014 in scene 3254, entrance 47, story 55. The native
parent 3262 uses `961(54799, 37572, 92, 2, 1216)` for the circle beside
the player. The dispatch resolves packet 08DDCE06 and returns 0 once
per engine after poll 1400. The original delayed script enters
`WarpCircle_CreateFromScript` (0805376C) on each engine. The circle's
rendered sprite is lifted by `WarpCircle_TickIdle` (08052A40). Its
lift is 2 at poll 1402, then reaches 24 at poll 1413 and holds through
the close at 1414, while the fresh controls have no active circle.

The same procedure and arguments also exist in parent 2703 in scene
2698. The Sealed Prison start placed the circle beyond the stationary
player's proximity radius. Lifeless Town starts the player over the
circle and witnesses the original lift update using only idle input.

Changing only the ROM-side lift from 2 to 0 in the first present sample
caused the supplemental comparison to reject poll 1402.

## Additional Armor placements

These recipes reuse the scene-body observer in the Armor variants'
original rooms. Each starts from a stock post-fight checkpoint with
the selected body absent, then calls its literal native argument list
once after poll 1400. Both engines enter `Armor_Create` (0818C674).
Both lists contain the selected mode-4 body from poll 1401 through
poll 1412, and the fresh controls keep it absent.

| Recipe | Bank and room | Parent and dispatched procedure | Body ID and position |
|---|---|---|---|
| [Iron](../tools/portcov/recipes/iron-armor-placement.json) | 0011, scene 3095 | 3098 → 1629 | 28191 at (1664, 512, 1280) |
| [Frost](../tools/portcov/recipes/frost-armor-placement.json) | 0031, scene 4017 | 4014 → 1636 | 39557 at (1792, 256, 1280) |
| [Flame](../tools/portcov/recipes/flame-armor-placement.json) | 0040, scene 4579 | 4576 → 1634 | 42887 at (1664, 512, 1920) |
| [Cloud](../tools/portcov/recipes/cloud-armor-placement.json) | 0043, scene 4787 | 4784 → 1632 | 26223 at (1664, 512, 2176) |
| [Dual](../tools/portcov/recipes/dual-armor-placement.json) | 0063, scene 5846 | 5843 → 1638 | 14825 at (1792, 256, 1280) |

The Earth body is already present at that scheduler boundary in both
tested stock rooms (0021 and 0054). A second creation gives duplicate
IDs. Bank 0060 similarly has its Cloud body already present. The
earlier Flame and Frost rooms supply the same spawner variants as
0058 and 0056 with one recipe for each variant.

## Hresvelgr event input lock

[The input-lock recipe](../tools/portcov/recipes/hresvelgr-event-input-lock.json)
uses checkpoint 0023, scene 3588, story 82. Parent 12942 installs 12943
as the first-event callback. The arena creates Hresvelgr during scene
setup, so the recipe uses the live arena and invokes the callback's
native event preparation directly at full gauge (1019/1019). Both
engines resolve packet 08E1B0BE and return 0 after one stage dispatch
following poll 1710. Both retain (2816, 512, 2816) through poll 1741
despite the twelve Up+Right samples. The command-omitted runs move to
(2816, 512, 2672) on the same samples. The control effect is observed
through player position in the fixed projection.

## Vanargand interlude approach

[The interlude recipe](../tools/portcov/recipes/vanargand-interlude-approach.json)
uses checkpoint 0070 in scene 6165, story 187. Parent 13052 names 6167 as
the first interlude in its phase queue. Both engines invoke 6167 after
poll 1400 with the arena loaded and its initial gauge at 8004/8004.
The dispatcher resolves packet 08E549AB, runs once and returns 0.
The original `SceneMessages_ScriptStart` (08020DF0) runs on both
engines. The interval covers the opening movement of that callback.
With the same twelve Up+Right samples, the closing position at poll
1431 is (1376, 256, 1340) with staging and (1280, 256, 1244) in both
controls. The two fresh replays returned the same observed positions.

## White Forest Axe placement

[The Axe recipe](../tools/portcov/recipes/axe-landing-placement.json)
starts from checkpoint 0030. Autopilot authored a flat controller route
from scene 4006 through 3960, 3967, 3972 and 3992 to Axe's scene 3998.
The recipe records the inputs, missing poll frames, UTC clock and solar
policy. The battery uses the standard Autopilot solar header word 230.
A fresh independent replay of the full input prefix matched through
poll 5279, before staging. At that poll both engines have a live enemy
registry manager and the saved flag at r708[0x148.5] is set, so the
original spawn in parent 3997 is dormant.

Both engines stage the original `1625(52478, 0, 0, 0, 1148)` call at
the first scheduler entry after poll 5279. The dispatcher resolves
packet 08DF14F2, runs once and returns 0. Both runs enter the original
`Axe_Create` (080FF754). At the closing poll 5295, body 52478 has
mode 4 and position (1408, 495, 1408). The ordinary projection also
shows this actor at 900 HP. The fresh omitted-command controls have
no body with this identity at the close.

## San Miguel Kuro placement

[The Kuro recipe](../tools/portcov/recipes/san-miguel-kuro-placement.json)
uses checkpoint 0017 and a short controller route from transit scene
2553 to shop 2537. At the recipe's fixed nighttime RTC, procedure 1783
selects the shop's ordinary nighttime branch. Parent 2488 initializes
the NPC manager and leaves Kuro absent. The same route by day already
places Kuro during setup, before any eligible scheduler boundary.

Both engines run the original `1790(1408, 640, 64, 0)` after poll 2552.
The call computes the native floor height and invokes the tag-zero
creator. Both observe one mode-7 scene body 20962 at (1408, 512, 640)
from poll 2553 through the closing poll 2568. The separately booted
controls keep that body absent. The existing scene-body observer
supplies the per-poll comparison for this NPC as well as enemies.

## Options tutorial Otenko

[The tutorial recipe](../tools/portcov/recipes/options-tutorial-otenko-placement.json)
boots checkpoint 0017, opens Options from the title, and selects the
first tutorial topic using ordinary controller input. Scene 1480's
parent 1474 normally invokes 1482 for eligible topics. A separate
controller probe with the fourth topic called 1482 during the parent
callback. The first topic builds the same tutorial playback context
and leaves actor 35499 absent.

Both engines dispatch original 1482 once after poll 1410. The recipe
observes the native controller's mode-7 body at display anchor
(60, 140, 0) from poll 1412 through 1800. The interval also enters the
native update and scripted-curve routines. The independent controls
retain the same tutorial scene with no such controller body.

## Dream Otenko placement

[The dream Otenko recipe](../tools/portcov/recipes/dream-otenko-placement.json)
uses checkpoint 0001 and the same opening input prefix as the Ratatosk
recipe. Parent 6549 in scene 6554 calls `1676(960, 1472, 1, 0)` in its
ordinary placement sequence. At this checkpoint the scene actor manager
first appears at poll 1463, with Otenko absent. Stage those exact four
words once at the following scheduler boundary. Both engines observe
the actor's mode-7 body 40190 at (960, 288, 1472) on poll 1464, then at
(960, 256, 1472) as it settles. The body remains at this position at
poll 1484 and stays absent throughout the omitted-command controls.

## Violet's Warehouse choice

[The Warehouse recipe](../tools/portcov/recipes/san-miguel-violet-warehouse.json)
takes the same bank route to shop 2537 by day. Parent 2488 places Violet
and binds procedure 2490 as her interaction. At poll 2552 the player
is at (1926, 256, 1152) and Violet's body 26483 is live at
(1664, 256, 640). Stage 2490 once and let the native movement cue bring
the player to (1664, 256, 768). The same A press at poll 2634 selects
the first choice, Warehouse, in both staged runs.

A separate single-poll ROM body read at 2552 confirmed Violet's
mode, identity and position. Both runs enter scene 2538 and call
the native `Storage_Create`. At the closing poll 2700 the staged runs are still in the Warehouse.
Both fresh controls remain in scene 2537 on the same inputs.

## Smith's forge Result Menu

[The forge recipe](../tools/portcov/recipes/smith-forge-result-menu.json)
runs the controller route from bank 0017 through the San Miguel map
to Smith's room 2126. It opens his forge through dialogue and selects
equipment and consumable slots 2 and 2 in scene 2127. Both engines
enter result scene 2128 with Smith's task initialized. The native
arrival callback in parent 2131 opens the Result Menu after poll 3142.

The recipe invokes that same zero-argument procedure 2123 once after
poll 3132, ten polls before the ordinary scheduler call. The dedicated
observer follows priority list 11 on each engine, selects the original
Result Menu update and destroy callbacks, and checks both selected slots
and the intro phase frame at every poll. At poll 3142 each staged menu has
slots 2 and 2 and reaches frame 9. The freshly booted controls still
have no Result Menu task. The interval closes before the natural call
could open a second task.

Changing only the ROM menu's phase frame from 1 to 0 at poll 3134
caused the comparison to reject that poll.

## Dark Loans generator arrival

[The Dark Loans replay](../tools/portcov/recipes/dark-loans-generator-arrival.json)
derives both checksummed copies from checkpoint 0032. It applies the
documented overdue setting from
[the Dark Generator investigation](unit-identities_2026-11-25.md#magic-cannon-dark-generator-and-muspell-head).
At the fixed RTC, the native overdue check in 871 selects 1001,
which calls 1002 and opens the loan dialogue through 1003.

The recorded A presses advance to the fade that separates phases 1
and 2. At poll 1795 both engines have the event loaded and the work-floor
player body absent. Stage 1003 once during this fade. Both engines call
`DarkGenerator_CreateFromScript` (081C27EC) and place body 62955,
mode 0, at (2176, 256, 1152) by poll 1796. The body stays there through
poll 1820 and remains absent in both omitted-command replays. The
ordinary fade completion runs 1003 after poll 1824, beyond the close.
This case witnesses the arrival and generator creation. The later
interaction prompt and treadmill work have separate native callbacks.

## Hresvelgr arena exit

[The arena exit replay](../tools/portcov/recipes/hresvelgr-arena-exit.json)
uses stock checkpoint 0023 and the full-gauge scene 3588. Procedure
12944 passes 3591 as the continuation to 1151. The recipe invokes the
original continuation early, once after poll 1710. It exercises the
exit and return path while the gauge is 1019/1019.

Both engines reach room 3583 through entrance 58 and place the player
at (2944, 512, 2694) by poll 1732. At the closing poll 1748 the player
is still there at story 82. The fresh omitted-command runs stay in 3588
at (2816, 512, 2816).

## Hresvelgr Ancient Tree placement

[The placement replay](../tools/portcov/recipes/hresvelgr-ancient-tree-placement.json)
derives a separate battery from 0023 with scene 3583
(`game+0x5A4`) and entrance 58 (`vars+0x70`). The arena exit recipe
observes the same return room, entrance, story, and player spawn.
The derivation preserves checkpoint 0023's story and rebuilds both
checksums. Native parent 3592 initializes the actor manager and places
Trinity in the entrance-58 branch. Its entrance-57 and entrance-59
branches also place Hresvelgr during room setup.

After the alternate entrance has initialized, both engines invoke
`1681(2944, 1762, 5, 0)` once after poll 1400 and run the native
`Hresvelgr_Create` (081A3270). The new body is 49271, mode 5, at
(2944, 512, 1762) through poll 1412. Both omitted-command controls
keep that body absent.

## Vanargand arena exit

[The arena exit replay](../tools/portcov/recipes/vanargand-arena-exit.json)
uses stock checkpoint 0070 in scene 6165. Parent 13052 installs 6171
as the exit callback. The door routine requires the arrival flag at
`vars+0x6E` bit 1 to be clear. The port probe observed its release at
poll 1414, after ordinary scene setup. The staged call after 1415
uses the original callback early with the full 8004/8004 boss gauge.

Both engines load scene 6160 and the same arrival path. The player
reaches (1344, 256, 1152) and remains there at poll 1460. Both fresh
controls stay at (1280, 256, 1280) in the original arena.

## Nidhoggr deck exit

[The deck exit replay](../tools/portcov/recipes/nidhoggr-deck-exit.json)
uses checkpoint 0045, starts the boss through the ordinary entrance
timer after poll 1413, and waits for the arrival flag to clear.
Procedure 4909 installs 4911 as the exterior fight's exit callback.
The recipe dispatches it once after poll 1418 while the gauge is
6609/6609, exercising the native exit early.

Both engines open scene 4915 through entrance 57. The player reaches
(2944, 256, 3712) at poll 1425 and remains there through 1445. The
omitted-command runs stay in scene 4906 at (4352, 256, 2816).

## Ratatosk Dark Castle exit

[The Dark Castle exit replay](../tools/portcov/recipes/ratatosk-dark-castle-exit.json)
boots stock 0065. Procedure 5968 creates Ratatosk while room 5965 loads
and installs 5971, which passes exit 5967 to 1151. The witness dispatches
that original exit early after poll 1450 with the gauge at 4040/4040.

Both engines load the return room 5952 through entrance 58 and put the
player at (2176, 512, 2432) through poll 1494. The separate controls
remain in the original room at (2048, 512, 2816).

## Carmilla dialogue after Vanargand's exit

[The dialogue replay](../tools/portcov/recipes/vanargand-exit-carmilla-dialogue.json)
starts with the same stage 6171 as the shorter arena exit recipe.
After the native arrival in 6160, ordinary A presses advance the
Carmilla dialogue in procedure 6056. Both staged engines finish this
dialogue and enter scene 6172 with the player at (2328, 256, 1447).
At the declared close of 3240, both omitted-command runs are still
in scene 6165 with their original position and story.

## First ship Octopus placement

[The first ship replay](../tools/portcov/recipes/first-ship-octopus-placement.json)
uses the room, entrance, and story from a controller route from 0038
through scenes 4359, 4366, 4370, 4376 and 4381 to 4387. The route
equipped the Cloud Lens and used it to clear 4381's CD23 puzzle block.
At scene 4387, story 119, entrance 7, stock setup places all three
Octopuses while initializing the actor manager.

The derived battery starts at that same room entry and selects parent
4385's native Slime branch by setting enemy-count slot 0
(`vars+0x6E` bit 2). Both checksummed copies derive from 0038 through
`octopus-slime-branch`. The native scene sets up the registry and
places three Slimes before staging. Both engines dispatch original
`1584(23448, 0, 0, 2)` once after poll 1400. That procedure creates
the original three Octopuses through its bounded repeat. Each has
308 HP in this branch and the first mode-4 body stays at
(2464, 512, 3232) through poll 1412. The omitted-command runs retain
the three Slimes and keep the Octopus bodies absent.

## Ending arrival after Vanargand's exit

[The ending arrival replay](../tools/portcov/recipes/vanargand-exit-ending-arrival.json)
starts with the same single stage 6171 and advances the native dialogue
using A. After the first return and the scene 6172 dialogue, the movie
returns to scene 6160, finishes the next dialogue sequence and opens
scene 6322 at story 189. Both staged engines complete through poll 8390.
Both controls stay in the original scene 6165 at story 187.

At the transition the native actor manager is destroyed. Its destructor
frees the node and clears the manager global, leaving the old list head
behind. Independent reads from the stock 0071 battery showed both engines
clearing the manager at poll 1395 and retaining that old head. In the
long staged movie the presentation scene reuses the old allocation,
and the former actor word becomes 0x260359 at poll 8376 on the port.
The projection now follows the node only when the manager is live. The
layout stays the same, and malformed node data under a live manager
still fails.

## Vanargand Head foreground

[The Head replay](../tools/portcov/recipes/vanargand-head-foreground.json)
uses stock 0071 in the initialized scene 6322. Parent 6326 installs
6313 as a proper callback when it starts cutscene 148. The native
port probe reached the callback after poll 2475 with idle input.
The recipe calls it early, once after poll 1400.

Both engines enter `VanargandHead_Create` (081F2034). The renderer's
foreground sprite starts disabled at poll 1401, then enables at
screen position (-58, 74) at 1402. Those values agree through poll 1412.
Both controls keep singleton slot 7 empty. The comparison checks the
original task callbacks, enabled bit, and sprite position at every
reviewed poll. Changing only the ROM enabled bit at 1402 rejects
that poll.

A separate `sceneBody` probe found different raw position words in
the initial registration at 1401. The port returned (31830, 0, 0)
and the ROM returned (-15820, 512, 1584). The original constructor
passes a local vector to `SceneActors_Initialize` before initializing
it. The paired observation covers the initialized foreground display.

## Otenko at the Lifeless Town Pile Driver

[The Lifeless Town replay](../tools/portcov/recipes/lifeless-town-piledriver-otenko.json)
starts stock 0016 in scene 6201. Parent 6202 registers 2944 as the
native entrance-57 callback. The recipe uses initialized entrance 7,
where Otenko is absent, and invokes 2944 after poll 1418. The callback
initializes the ambient actor manager and places Otenko by the
Pile Driver's usual anchor.

Both engines register body 40190, mode 7, at (1920, 544, 1920) on
poll 1419. It settles at (1920, 512, 1920) on the next poll and stays
through the declared close at 1430. Both fresh controls leave it
absent. This witnesses the native entrance callback and NPC placement.

## Lifeless Town outdoor Pile Driver sprite

[The outdoor sprite recipe](../tools/portcov/recipes/lifeless-town-piledriver-sprite.json)
uses the same stock 0016 entrance-7 start in scene 6201. The earlier
[Pile Driver identification](unit-identities_2026-11-25.md#pile-driver)
documents the outdoor apparatus at story 59. A local story-59 replay
recorded parent 6208 calling 6182 with the scalar argument 0 during room
setup. The stock story-58 room leaves the apparatus absent and supplies
the initialized room for that same call after poll 1418.

The live Pile Driver task on each engine initializes and enables the
outdoor palette sprite at frame 0 and world position (1920, 512, 1920)
by poll 1419. The pose agrees through 1430. Both fresh omitted controls
keep the sprite absent. The paired observer checks the native task
callbacks and samples only the active, enabled sprite in outdoor mode.
The later arena interaction begins with a different original procedure,
6183, and needs the native purification setup.

## Count purification closing fade

[The closing fade recipe](../tools/portcov/recipes/count-purification-fade.json)
derives bank 0016 to scene 6195, entrance 102, story 59, the indoor
arena documented in the [Pile Driver identification](unit-identities_2026-11-25.md#pile-driver).
Only those three save fields change. During room setup, procedure 6199
calls 6183, creating the indoor Pile Driver with the Count tethered and
the original purification scripts registered.

The normal input prefix advances the room's dialogue with A. The
attached actor stays live while the empty 0/2000 gauge advances the
device through its completion. In the unstaged probe, the Pile Driver
calls 6185(8) from its lifecycle at poll 2435 and then 6185(9) from
its background effect at poll 2530. The recipe stages only 6185(9)
after poll 2474. The previous fade has finished at level 64, and the
scene and tethered subject are already initialized.

On both engines the original callback starts the closing fade.
The background and object levels agree on every sampled poll and reach
47 at poll 2510. Both fresh omitted controls stay at 64 through that
poll, 20 polls before the natural callback. The gauge remains at
0/2000 in all runs.

## Nidhoggr rematch deck exit

[The rematch recipe](../tools/portcov/recipes/nidhoggr-rematch-deck-exit.json)
derives checkpoint 0045 by selecting scene 6421 and the entrance 47
registered by 6422. Story 143 and the battle equipment stay as saved.
Scene 6421 creates the native exterior boss in its normal setup and
supplies procedure 6424 as its exit. Native arrival callback 6423
runs at poll 1413, and the full 6609/6609 gauge and player position
(4352, 256, 2816) are stable at the staged boundary after 1425.

The zero-argument exit runs once and enters the rematch interior 6425.
Both engines run its native setup, reach (2944, 256, 3712) at entrance
47, and report the interior gauge 1198/1198. The ordinary Up+Right
input approaches the active duel. Both engines enter
`NidhoggrDuel_SpawnTargetedProjectile` and agree on the player's
damage, knockback, and position at every poll. At 1692 the player
has 290 life and is at (2944, 256, 3177). Both fresh omitted controls
move on the exterior and retain 320 life, the full 6609/6609 gauge,
and position (4352, 256, 2552).

## Count purification story completion

[The story completion replay](../tools/portcov/recipes/count-purification-completion.json)
uses the same indoor battery and waits through the natural closing fade.
With only controller input, its two fade continuations run 6189 at
poll 2658 and 6190 at 2674. Procedure 6190 starts the completion
presentation and schedules 6191 after 146 frames. It ordinarily runs
after input poll 2820.

Stage that zero-argument continuation once after poll 2805, with the
presentation in progress. By poll 2806 both engines advance story 59
to 63 via the Count branch of 6192. At the closing poll 2818 the scene
remains 6195 and both fade levels reach 59. Both omitted controls stay
at story 59 with fade levels 64 until that close.

## Ratatosk rematch stage icon

[The stage icon replay](../tools/portcov/recipes/ratatosk-rematch-stage-icon.json)
derives checkpoint 0065 by selecting the original rematch room 6431.
Story 170 and entrance 47 match the stock checkpoint. The rematch's
entrance procedure 6432 registers zero-argument callback 6433, which
uses 6366 to start the native stage icon timer.

With Ratatosk live and the gauge at 4040/4040, stage 6433 once after
poll 1400. The original timer opens the icon after poll 1416, and
both engines observe its reveal frame advancing to 11 by the close
at 1428. The game's ordinary entrance callback still runs at 1413
in all runs and schedules its display for after 1429. Both fresh
omitted controls keep the icon absent through the close. The observer
compares the initialized and enabled sprite, reveal progress, and the
native update and destruction callbacks.

## Earth Armor in Ancient Tree

[The Earth Armor recipe](../tools/portcov/recipes/earth-armor-placement.json)
uses the normal south entrance 7 registered by 3467 in scene 3466.
The derived 0021 battery changes only the entrance. At the stock event
entrance 97, 3461 selects 3463, which calls
`1630(44573, 2176, 2176, 64, 860, 1148)` during room setup.
At entrance 7 the same room procedure selects its ordinary enemy
branch. The body registry is live and the Armor body is absent.

Invoke the six original scalars after poll 1400. Both engines register
body 44573 in mode 4 at (2176, 512, 2176) and agree on its placement
through poll 1412. Both fresh omitted controls keep the body absent.

## White Forest Mummy placement

[The Mummy recipe](../tools/portcov/recipes/white-forest-mummy-placement.json)
uses stock 0031's room 4017, story 103 and entrance 97. Parent 4014
selects the native enemy-count branches. A slot-0 probe recorded
`1501(313, 1, 1, 0, 1, 0)` in room setup and the original Mummy
present at (1920, 256, 1664). The recipe's named battery derivation sets
slot 1, which creates the native Dog while leaving the Mummy absent.

The intact registry contains the Dog before dispatch after poll 1400.
The original 1501 call selects 1503 and adds Mummy body 313 in mode 4.
Both engines agree on its position from poll 1401 through 1412.
Both fresh controls retain the Dog and keep the Mummy absent.

## Sealed Prison opening Otenko arrival

[The opening arrival replay](../tools/portcov/recipes/sealed-prison-otenko-arrival.json)
starts stock 0002 in scene 2698 at story 2. The recorded Up+Right input
and A presses advance the opening. Parent 2629 starts cutscene 5 and
registers its Otenko placement. The natural probe entered 2629 at poll
1904 and called 1676 with the words `[896, 1980, 5, 1, 0, 0, 0, 0]`
at poll 1905.

The stage uses those eight words after poll 1890 with the room actor
manager already live and Otenko absent. Both engines create mode-7
body 40190 at (896, 288, 1980), then settle it to (896, 256, 1980).
Both fresh omitted controls keep it absent through poll 1903, before
the natural cutscene runs.

## Dark Loans work result

[The work result replay](../tools/portcov/recipes/dark-loans-generator-result.json)
uses the same documented overdue 0032 battery as the generator arrival.
It lets every arrival and prompt callback run naturally. The alternating
A and Left inputs drive the live treadmill and exhaust the work balance.
The original task leaves work after poll 3916 and opens its ending
presentation. The natural port observation calls `1006(0)` from
`DarkGenerator_CallEndScript` at poll 4006.

The recipe dispatches that same scalar callback once after poll 3977,
while the ending presentation is already in progress and the player is
at (896, 384, 1408). Both engines run the native result movement and
reach (960, 320, 1408) by poll 3985. Both fresh controls retain the start
position through the closing poll 3998, before the native result timer.
The movie stores one controller sequence plus the recorded no-poll frames.

## White Forest Trinity release

[The Trinity recipe](../tools/portcov/recipes/white-forest-trinity-release.json)
derives bank 0030 to scene 3931, entrance 7, story 97. The stock
equipment already includes Bomber frame 9. The original White Forest
route acquires that frame before this encounter. The recipe changes the
room, entrance, and story fields and uses ordinary controls to equip
the existing Bomber.

The live grenade contact breaks prop E912 on both engines. Its original
callback 3845 runs after poll 2030, releases Trinity, starts the sparkle
and opens cutscene 55 in 3791. The A inputs advance the natural
dialogue and let the last message close. The unstaged probe reached
the registered completion 3770 after poll 3012.

Stage 3770 once after 2990, with the release and dialogue finished.
Both engines advance story 97 to 98 by the closing poll 3000 and remain
in scene 3931. Both fresh omitted controls retain story 97 at that poll.

## Vanargand Coffin Bike start prompt

[The start prompt recipe](../tools/portcov/recipes/vanargand-coffin-bike-start-prompt.json)
uses stock 0071 in ending scene 6322. Parent 6326 registers callback
6308 for the end of cutscene 148. The ordinary A inputs advance
the dialogue while the original head and rider initialize.

The native closing step runs after poll 6526 and calls 6308 on the
following poll. Stage the same zero-argument callback after 6526
and close at 6527. Both engines create the registered and enabled
Coffin Bike stage icon at reveal frame 0 with no indicators revealed.
Both fresh controls still have no icon at that poll. The interval
closes before the ordinary dispatcher creates it.

## Best ending Coffin Bike Otenko arrival

[The ending Otenko replay](../tools/portcov/recipes/best-ending-coffin-bike-otenko.json)
uses stock 0084 and the best-ending scene 6323. Its original 6330
callback selects cutscene 149 through 6328. The ordinary input
probe reached the registered Otenko placement 6317 after poll 2458.

Stage that zero-argument callback after poll 2432 with the rider and
body registry initialized. Both engines create the original manager
and place Otenko body 47924 in mode 7. It moves from the callback's
initial coordinates to the display anchor (-20, 120, 0) by poll 2434.
Both engines agree through poll 2456. The two omitted runs keep Otenko
absent through that close, before the normal cutscene placement.

## Ancient Tree Trinity arrival

[The Ancient Tree arrival replay](../tools/portcov/recipes/ancient-tree-trinity-arrival.json)
uses stock 0025 in scene 6211, story 84, entrance 7. Procedure 6213
binds 3349 to entrance 62 in the same room. A separate entrance-62
probe at story 91 observed 3349 initializing the actor manager and
calling the original Otenko and Trinity placements. Trinity uses
`1677(27, 1878, 2512, 1, 0)`.

The stock entrance-7 start has an initialized player and body registry
and no Trinity. Stage the zero-argument entrance callback after 1418.
Both engines call the original story-character creator and register
Trinity as body 61889 in mode 7 at (1878, 512, 2512), through poll 1436.
Both fresh omitted runs keep that body absent.

## Sabata White Forest arena exit

[The arena exit replay](../tools/portcov/recipes/sabata-white-forest-arena-exit.json)
uses stock 0033 in scene 4233, story 113. The native setup calls 4235
and registers 4236 and 4237 for Sabata. Procedure 4237 supplies 4238
as the original continuation to 1152. The tested sword approach left
the gauge full, so the staged replay uses the registered zero-argument
exit directly in that initialized arena.

Both engines have gauge 1612/1612 and player position (2432, 256, 3456)
at the boundary after poll 1440. The exit enters scene 4227 through
entrance 58 and reaches (2432, 256, 3570) through 1482. Both fresh
omitted controls stay in the arena at the original position. This
witnesses the script-driven return ahead of combat completion.

## Vanargand dream timed transition

[The dream transition replay](../tools/portcov/recipes/vanargand-dream-timed-transition.json)
changes the entrance of stock 0001 from 59 to the native battle
entrance 47. Scene 6554 and story 1 stay at their saved values.
The mode-0 Vanargand setup in 6557 creates the live boss and registers
the 1800-frame timer for 6546. The unmodified timer fired after poll
3197 in the port observation.

Stage that zero-argument callback after 1700 and advance the original
cutscene with A. The native continuation 6556 moves the staged pair to
entrance 59 and its mode-2 scene setup. At poll 2195 both staged runs
show a 1000/1000 gauge and player pose (1280, 256, 1280) with 170 life.
Both omitted controls retain the fight's 30000/30000 gauge at
(1880, 256, 1280) with 158 life from the ordinary fight.

## Earth Armor combat release

[The combat release replay](../tools/portcov/recipes/earth-armor-release.json)
uses stock 0021 at entrance 97 in scene 3466, story 75. Ordinary
movement and dialogue reach the native 3464 camera cue and then
3465 at poll 1953. Procedure 3465 takes no arguments and sends the
original message 0 to Earth Armor body 44573.

At poll 1900 the original body is already live in mode 4 at
(2176, 512, 2176). Staging 3465 then starts its approach earlier.
The ordinary 3465 callback still fires in both scenarios. At poll
2280 the staged Armor is at (2176, 512, 3887) and its contact has
taken the player from 200 to 184 life. Both omitted controls still
have 200 life with the Armor at (2176, 512, 3810).
