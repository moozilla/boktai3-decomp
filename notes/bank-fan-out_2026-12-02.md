# Bank fan-out

Tags: #port #coverage #tooling #scripts

The port coverage quick checkpoints come from the translation savestate bank.
Generate the 8 KB batteries with `tools/assets/saves.py bank --make`. That
derivation stamps the game-state header and sets the normal Continue flag.
The fan-out recipes use the resulting digest-pinned batteries and controller
input from power-on. The pinned manifest is
[bank.json](../tools/portcov/bank.json).

To inventory the runtime starts from the repository root, use the private game
and harness builds for this worktree:

```sh
build/venv/bin/python tools/assets/saves.py bank --make
node tools/portcov/bank-inventory.mjs > build/bank-inventory.jsonl
node tools/portcov/bank-inventory.mjs 0005 0022 0045
```

The inventory uses the first nine runs of the committed smoke movie, through
300 neutral frames after the last Continue press. It samples the zero-based
input poll 1688 with the fixed RTC and solar settings in the replay library.
The saved and booted scene, story and entrance appear separately. The boot
also reports whether player slot 0 exists, the selected inventory slot, the
sword ID or zero-based gun frame ID, and the selected lens ID, if present.
Use `--engine=port` or `--engine=rom` to run just one observer, for example
to inventory the ROM while the port builds. The inventory is a routing aid.
Coverage evidence comes from paired replay of the committed movies.

A save named “after” a boss can preserve a departure scene whose story flag
bypasses the combat. The paths to Hresvelgr and Ratatosk start from 0022 and
0064 respectively. For Armor, 0004 approaches room 2803 before the defeat
flag and 0005 starts there after it. The first priority is 0045, which starts
in Nidhoggr's form 2 scene 4906 at entrance 48 and story 143.

## First combat witnesses

| Recipe | Reviewed outcome |
| --- | --- |
| [Nidhoggr form 2](../tools/portcov/recipes/bank0045-nidhoggr-contact.json) | In scene 4906, story 143, take 46 damage at poll 1933. Saved and player life remain at 274 at poll 1994. The paired trace includes `Nidhoggr_UpdateDetachedAttackEffect` (0818FC00) and `Nidhoggr_ChangeCompletedPartState` (08190C98). |
| [Vanargand paired attack](../tools/portcov/recipes/bank0070-vanargand-contact.json) | In scene 6165, story 187, take damage at polls 1734, 2150 and 2243. Saved and player life fall from 460 to 314 at poll 2267. The paired trace includes `Vanargand_UpdateFacingPairAttack` (081A9BB4), `Vanargand_UpdatePartGroundStrike` (081B28D8) and `Vanargand_UpdateSweepingProjectileAttack` (081AA788). |

Replay the recipes independently, then check their declared outcomes against
both input-poll logs in the completed run directory:

```sh
build/venv/bin/python tools/portcov/rebuild.py -j1 --entry-only --fresh --only '^auto/bank(0045|0070)-'
name=bank0045-nidhoggr-contact
node tools/portcov/bank-outcome.mjs "tools/portcov/recipes/$name.json" "build/portcov/runs/auto/$name"
```

The closing neutral poll records the gameplay state after the damage.
These recipes are ordinary play. The batteries have no additional edits.
The authoring probes read the running game and only the recorded controller
input is replayed. The lane outcome checker independently checks explicit
pre- and postconditions against both logs after the ledger's full comparison.

## Fan-out from distinct starts

| Recipe | Reviewed outcome |
| --- | --- |
| [Bronze Armor approach](../tools/portcov/recipes/bank0004-armor-dialog.json) | Advance the entrance dialogue and walk through the north exit. The scene changes from 2799 to 2803 at poll 2506 and the player settles at (1408, 256, 3206) by poll 2586 with life 98 and story 23. |
| [Hresvelgr arena](../tools/portcov/recipes/bank0023-hresvelgr-contact.json) | Step east in scene 3588 and take 20 damage at poll 1825. The player reaches (3276, 512, 2832) with life 125 at poll 2003. The scene still has active Hresvelgr effect and shot tasks at story 82. |
| [Nidhoggr duel](../tools/portcov/recipes/bank0046-nidhoggr-duel.json) | The duel in scene 4915 is a separate encounter from form 2. Life falls from 305 to 271, 256 and 222 at polls 1862, 1982 and 2183. The player is still live at poll 2211. |
| [Ratatosk approach](../tools/portcov/recipes/bank0064-ratatosk-door.json) | Climb the stairway from entrance 7 in scene 5948. Enter scene 5952 at poll 2107 and reach the encounter dialogue position (2176, 512, 2048) with story 169 and life 410 at poll 2488. |

The inventory booted every one of the 83 pinned batteries on each engine.
The observers agreed on scene, entrance, story, player presence and loadout
at poll 1688 in every case. Checkpoint 0039 matched on its retry after the
first ROM process timed out during the sweep. Twenty-three starts had no
player slot at that poll, including the world map and some cutscenes. The
private logs are under `build/`.

All six recipes above completed both local replay and the ledger branch's
`portcov-v3` replay, which also compares supported boss and scene actors.
The outcome checker passed on each pair. The coordinator's combined rerun
determines coverage.

## Combat follow-ups

| Recipe | Reviewed outcome |
| --- | --- |
| [Bronze Armor contact](../tools/portcov/recipes/bank0004-armor-contact.json) | After entering 2803, approach the live Bronze Armor. It has 360 HP at poll 2511. The player first loses life at poll 3187 and ends the approach with life 50 at poll 4151. The boss is still live and in pursuit. |
| [Nidhoggr falling attack](../tools/portcov/recipes/bank0045-nidhoggr-challenge.json) | Change the approach and reach (4577, 256, 2816) in scene 4906. The player takes damage at poll 1951 and settles at 274 life. The replay through poll 2184 enters `Nidhoggr_CreateFallingAttackEffect` (0818FA54) and `Nidhoggr_UpdateFallingAttackEffect` (0818F6A4). |
| [Nidhoggr duel approach](../tools/portcov/recipes/bank0046-duel-strike.json) | Advance and swing in scene 4915. The player reaches (2961, 256, 2886) at poll 2074 with all 305 life. The paired trace enters `NidhoggrDuelBurst_OnContact` (08047F68). |
| [Vanargand sword hit](../tools/portcov/recipes/bank0070-vanargand-advance.json) | Advance toward Vanargand and swing. The same live actor loses 172 HP at poll 1730. The player then loses 76 life at poll 1733. At closing poll 2009 both actors are still present and Vanargand remains at 7,832 HP. |

Use the v3 ledger for the typed boss assertions in Bronze Armor contact and
Vanargand sword hit. A fresh replay and outcome check for all lane movies
can select `^auto/bank[0-9]{4}-`. The checker also rejected a deleted final
ROM sample and a one-sided life change in a previously completed run.

## Vanargand's drain and release

[Vanargand drain](../tools/portcov/recipes/bank0070-vanargand-drain.json)
continues the live arena fight from checkpoint 0070. Sword and gun
attacks lower Vanargand to 6,431 HP at poll 2634. The boss lifts the
player to y 781 and drains 280 life in five pulses while regaining
280 HP. The player returns to y 256 and damages the same boss again.
Both engines finish at poll 3154 with 56 player life and 6,529 boss HP.
The paired trace runs `Vanargand_UpdateTimedMode13`,
`VanargandCombat_UpdatePlayerCapture`, and `Vanargand_UpdatePlayerDrain`.

[Lost Paradise arrival](../tools/portcov/recipes/bank0069-vanargand-arrival.json)
starts before the warning scene at story 184. The approach event
advances story to 185 at poll 3425. Cross the wind corridor in 6142
and take the platform exit from 6147 into 6160. The scripted Vanargand
instance 222 has 1,000 HP during the dialogue. At poll 11995 the scene
changes to 6165 and story advances to 187. The live instance 274
appears with 8,004 HP at poll 12000 and lands its first hit at poll
12335. Both engines finish with the player at 384 life through poll
12390. The warning sequence enters `SceneCharacter_StartTimedState14`,
`SceneCharacter_WaitForTimedState15`, and
`SceneCharacter_WaitForTimedState16`.

## Ratatosk fight and the White Forest branch

[Live Ratatosk](../tools/portcov/recipes/bank0064-ratatosk-live.json)
continues the Dark Castle approach through the dialogue and into scene
5965 at poll 4953, advancing story from 169 to 170. The arena creates a new
Ratatosk instance with 4,040 HP at poll 4958. The player takes damage
starting at poll 5432 and reaches the closing poll 7068 alive with 143 life.
The replay enters `Ratatosk_UpdateTimedAttack`,
`Ratatosk_UpdateProjectileVolley` and `Ratatosk_OnBodyCollision`.

[Ratatosk sword hit](../tools/portcov/recipes/bank0064-ratatosk-strike.json)
changes the inputs immediately after the first player damage in scene
5965. Face east and attack. Ratatosk instance 138 drops from 4,040 to
3,921 HP at poll 5455 while the player stays at 372 life through poll
5524. Both engines reproduce the hit and enter
`Ratatosk_OnDamageCollision`.

[White Forest route](../tools/portcov/recipes/bank0030-axe-door.json)
backtracks from scene 4006 and passes 3960, 3967, 3972 and 3992 into scene
3998. On the way the player takes four damage beside the Slime in 3992
at poll 2651. The last poll, 3124, shows the player at the destination
with life 236 and an empty live actor registry. The pinned battery has
bit 5 of `r708[0x148]` set, which the room's own script uses to suppress
its Living Sword spawn. Checkpoint 0029 has the flag clear, but is eight
doors away on the shortest static route. The first controller attempt
from that start stayed in scene 3865 during its entrance event.

## Intro NPC fan-out

[Intro dialogue to the modifier menu](../tools/portcov/recipes/bank0000-intro-npc.json)
starts in scene 2201 at entrance 49. Advance the local dialogue to enter
scene 2202 at poll 1801. The field player is released at poll 1802 and the
playerless menu remains open through poll 3807 at story 64. The paired
trace runs `ModifierMenu_ApplyPendingSource`,
`ModifierMenu_DrawPendingChoice` and `ModifierMenu_HandleSelectionInput`.

## White Forest wall from an uncleared battery

[Trinity's wall](../tools/portcov/recipes/bank0029-open-trinity-wall.json)
starts at checkpoint 0029 with the Axe quest flag clear. Take the west
branch from scene 3874 through 3905, 3911 and 3917 to the Bomber chest
in 3923. The successful crossing uses marked terrain cells through
the spike passage. Two normal item uses restore life from 82 to 170
and then 220 at polls 11038 and 11428.

Return to 3931 at poll 13507. Equip frame 9 through the pause menu
and hit the wall with two grenades. Story advances to 98 at poll 16638
and the player remains alive at the closing poll 17352. The complete
paired trace took 27.61 seconds in the local run. It covers the wall
event in 17,369 port video frames. The archived b40 movie uses
205,671 frames to continue into the following room.

[Modifier menu exit](../tools/portcov/recipes/bank0000-modifier-exit.json)
extends the intro recording with a selection and Back presses. It enters
`ModifierMenu_SelectPendingSource` and `ModifierMenu_DrawUnavailableStat`.
Scene 2201 returns at poll 4041, the field player reappears at poll 4046,
and both engines close with the player at (1280, 256, 1024) through poll 5024.

The uncleared White Forest diagnostic continued from 3931 into 3938,
defeated the room opponent after Continue, then used safe cells around
the lava to reach 3960 and 3972. At story 99 both engines held Up at
(2591, 512, 1055) without crossing toward CD24. The port terrain and
moving-floor readers showed a missing cell at (9, 4) and an empty active
floor list. The 0030 route crosses that approach at story 101. Script
procedure 3976 sets the platform route and advances to story 101 on the
transit from scene 3955. The two blocked approaches led to the 3955 route documented below.

## Vanargand's head in the ending scene

[Vanargand head motion](../tools/portcov/recipes/bank0071-vanargand-head.json)
starts from checkpoint 0071 in the playerless scene 6322 at story 189.
The native script creates the head by poll 2500. Its raw fixed-point
position stays at (-409600, 0, 114688) through poll 6100. Continue the
dialogue until its motion is under way. At closing poll 8246 the same
actor is at (85329824, 0, 248628) with 1,000 HP. The paired trace enters
`SceneMover_InterpolateScreenX` (081EEE34) and
`VanargandHead_UpdateHitSensitiveDeparture`.

[Vanargand head teardown and return](../tools/portcov/recipes/bank0071-vanargand-departure.json)
extends that movie through script-driven teardown and recreation in 6322.
The shared registry has the moving instance at poll 8246 and is empty at
poll 9000. A second instance, ID 80, has 1,000 HP and the initial fixed-point
position at poll 11115. This interval exercises
`VanargandHead_RemoveSprites`, `VanargandHead_OnDestroy`, and
`VanargandHead_DestroyEffectPool` on both engines.

[Ending transition](../tools/portcov/recipes/bank0072-ending-transition.json)
starts from the following checkpoint in 6323. Advance the dialogue to
story 191 at poll 4107. The next poll enters scene 6587. At poll 4113
the field player is live at (1856, 256, 1431) with life 460. The two
engines reached the neutral closing poll 6427 with that state.

[Credits to epilogue](../tools/portcov/recipes/bank0086-credits-watch.json)
starts at the credits in 6595. Keep the controls neutral after Continue.
The credits finish at poll 8450 and the game enters 6612. The field
player returns at poll 8455. Both engines close at poll 8987 with story
192, 460 player life, and Otenko at (1273, 1024, 2859). The paired
trace includes `TextSequence_ReturnZero` and `PaletteTransition_CopyBanks`.

[Best ending results](../tools/portcov/recipes/bank0085-results-confirm.json)
starts at story 192 in 6612 with Otenko present. The epilogue advances
to story 193 at poll 4483 and releases the field player at poll 4484.
Continue the ending text to open the results in scene 6619. Press
Start after the display settles. The password display opens in 6623
at poll 7691 and is still active at closing poll 7803. Both engines
reproduce the scene transitions and enter `PlayStats_UpdateResults`,
`EncodedRecord_EncodeFields`, and `Password_Create`.

[Dream fight after the clear](../tools/portcov/recipes/bank0085-dream-strike.json)
continues from the same ending checkpoint through the password display
and the game's save prompt. Confirm the cleared-game save and Continue
from the title screen. Story returns to 1 and the opening narration
leads into scene 6554. The cutscene actor has 1,000 HP at poll 12830.
The scene resets at poll 15281 and creates the live Vanargand instance
287 with 30,000 HP by poll 15285. The first hit lands at poll 15929.
Both engines finish at poll 16933 with 29,904 boss HP and 161 player
life. The paired trace includes `Inventory_ResetEquipmentAssignments`,
`Vanargand_UpdatePartEmergence`, and `Vanargand_UpdateMode26`.

[Dream fight timeout](../tools/portcov/recipes/bank0085-dream-timeout.json)
continues the same fight into its timed exit. The live instance 287
is still at 29,904 HP at poll 17546. The player and actor registry clear
the next poll. The player returns with 170 life by poll 17551 alongside
the new 1,000 HP Vanargand instance 333. Ratatosk instance 339 appears
with 2,000 HP at poll 17617. Both engines agree through poll 18094.
The paired trace enters `VanargandPair_UpdateTimedExit` and
`Vanargand_UpdatePaletteTransition`.

## Live Axe from the uncleared checkpoint

[Live Axe contact](../tools/portcov/recipes/bank0029-axe-contact.json)
extends the ordinary route from checkpoint 0029. After Trinity's wall,
cross the lava room, win the two-opponent encounter in 3984 and collect
Frost. Bring the lens back through 3949, where three ice-block moves
hold the exit switch. A Frost shot removes the boulder from 4D9D in
3955. Stepping onto the box starts the platform transit and advances
story from 99 to 101 at poll 38043.

The transit makes the previously blocked route through CD24 usable.
Enter 3992 at poll 40620 and 3998 at poll 40931. The native Living Sword
(Axe), ID 52478, has 900 HP at poll 41000. Its first observed hit lowers
it to 834 HP at poll 41576. At closing poll 41780 the same actor has
558 HP and the player still has 21 life. The late paired trace includes
`Axe_OnAttackColliderContact` (080F75BC), `Axe_OnBodyContact`
(080F75C0), and `Axe_FireAttack` (080FCDEC).

The full portcov-v3 replay compares every poll from boot through 41780
with ROM function tracing enabled from boot. It passed all 11 outcome
assertions in 63.93 seconds. The earlier diagnostic started ROM function
tracing at poll 39000 and took 44.01 seconds. Its projected poll log is
byte-identical to the full run, and its ROM entries form a proper
subset. The shorter Trinity wall control showed the same relationship
and took 20.15 seconds with the late trace versus 27.61 seconds with
the full trace.

## Sabata's dream and the Sealed Prison

[Dream transition](../tools/portcov/recipes/bank0001-dream-transition.json)
continues after the dream fight from checkpoint 0001. In scene 6554,
the dialogue advances story from 1 to 2 at poll 3711. The player slot
is released at poll 3712 and recreated at (1088, 256, 1472) by poll 3716.
The teardown runs `Vanargand_DestroyAnimatedPart`,
`Vanargand_DestroyPartController`, and `VanargandProjectilePool_Destroy`.
The movie then reaches 6559 at poll 7591 and the Sealed Prison in 2698
at poll 8002. The field player returns with 50 life at poll 8007 and
holds that state through poll 8866. Both engines reproduce all eight
assertions in the recipe.

## Iron Armor contact and damage

[Iron Armor combat](../tools/portcov/recipes/bank0010-iron-fight.json)
starts in the Lifeless Town corridor at story 43, then heads north into
3095 at poll 1864. Iron Armor, instance 90, is present with 544 HP at
poll 1869. The player takes two 21-point hits before closing in and
landing three sword hits. Iron Armor has 475 HP and the player has
93 life at the neutral closing poll 4008. Both engines reproduced the
same actor, HP and positions. The paired trace includes
`Armor_SelectTimedAttack`, `Armor_SetPlanarVelocity`, and
`Armor_ReceiveColliderContact`.

## Otenko's chest lesson

[Chest lesson](../tools/portcov/recipes/bank0002-otenko-lesson.json)
boots directly into the Sealed Prison at story 2. Advance the entrance
dialogue and approach the northern ramp to trigger the chest lesson in
scene 2698. The scene registry starts empty and instance 40190 appears
by poll 5476. Continue Otenko's dialogue as the actor moves from
(896, 258, 1980) to (880, 258, 638). The script returns the player south
of the ramp at (896, 256, 1086). At the neutral closing poll 6480 the
actor is still present and player life remains 50. Both engines match
these observations, and the paired trace runs `Hud_ShowPanelFromScript`.

[First Bok and exit](../tools/portcov/recipes/bank0002-first-bok-exit.json)
continues the same checkpoint by walking east to the chest approach.
Open the chest and advance the item lesson to story 4 at poll 6982.
Return west and climb the northern ramp to 2705. The next lesson
advances story to 5 at poll 9412 while Bok instance 1378 has 43 HP.
Use the western passage around the blocked center lane. Three shots
defeat the Bok at poll 13012. Both engines reach scene 2712 at poll
13887 and finish at poll 15227 with the player alive at 32 life.

[Skylight lessons in shade](../tools/portcov/recipes/bank0002-skylight-shade.json)
continues into the two tutorial triggers in 2712 at the checkpoint's
default solar threshold. Otenko appears at the first trigger, and the
lesson advances to story 6 at poll 14998. The next trigger moves
Otenko and advances the story to 7 at poll 16352. Both engines close at
poll 16520 with 32 player life and Otenko at (1676, 256, 1070). The
paired trace enters `AreaEffect_EnableEntryFromScript` and
`AreaEffect_DisableEntryFromScript`. The saved calibration baseline is
-2. Two lower thresholds registered measurements at solar level zero.
The brighter branch needs a calibrated start.

[Crate and wall-cling lesson](../tools/portcov/recipes/bank0002-prison-crate.json)
continues north into 2719 with two living Spiders and then enters
2724. Push the corridor crate one cell east and follow the tutorial
across the ledge. Story reaches 8 at poll 21057. The next room, 2731,
creates two Slimes and advances to story 9 at poll 22088. Both engines
close at poll 22902 with the two Slimes alive, Otenko present, and the
player at (1920, 256, 2438) with 30 life. The paired trace includes
`PuzzleBlock_SpawnDirectionalDust` and `Spider_InitColliders`.

[Live Skeleton lesson](../tools/portcov/recipes/bank0002-skeleton-encounter.json)
continues through the northwestern exit of 2731 to 2738. The next
tutorial advances to story 11 at poll 31565. Enter 2744 before the
defeat event, and the room spawns Skeleton instance 4440 with 78 HP
at story 12. Clear the combat prompt and move into range. Five hits
lower the same Skeleton to 18 HP by poll 34889. Both engines finish
at poll 35376 with the player alive at 11 life. The paired trace
includes `Skeleton_ReactToContact` and `SceneActorReaction_TryStartContact`.

[Skeleton defeat](../tools/portcov/recipes/bank0002-skeleton-finish.json)
continues the same encounter. A healing potion restores the player from 11
to 51 life at poll 35547. Refill the gun with a consumable and land two more
hits, bringing the Skeleton from 18 to 4 HP and then to -10 at poll 36175.
Both engines run `Skeleton_UpdateDefeat`, move the Skeleton below the room,
and spawn scene actor 40190. The dialogue advances the story to 14, and the
player still has 51 life at the closing poll 37636.

## San Miguel shop transactions

[Accessory shop purchase](../tools/portcov/recipes/bank0007-accessory-purchase.json)
continues at the town map in 2553. Press R twice and confirm to enter 2052.
Approach Kid across the counter, finish his first conversation, then choose
Buy. Both engines enter the shop scene 2053 at story 30 and run the consumable
catalog move and purchase transition. In the source-port authoring probe the
first catalog item adds accessory 0 and takes the balance from 2977 to 2877.
Both engines close the shop and return the field player to (896, 256, 1152)
with 100 life. The closing poll is 3992.

[Weapon shop transactions](../tools/portcov/recipes/bank0007-weapon-transactions.json)
uses L twice at the town map to visit Cheyenne in 1928. Finish his first
conversation and choose Buy to enter 1929. Purchase the first two swords,
move the second from slot 2 to slot 3, discard the duplicate in slot 1, and
sell the sword in slot 3. Both function traces include
`Shop_BeginEquipmentCatalogMove`, `Shop_BeginEquipmentSwapPair`,
`Shop_BeginEquipmentRemoveMove`, and `Shop_BeginEquipmentSpecialMove`.
The paired outcome checks observe the town map, shop, and field return.
The player closes at poll 5127 with 100 life, at (896, 256, 1152) in 1928.

## Options tutorial actor

[Otenko tutorial return](../tools/portcov/recipes/bank0000-otenko-tutorial-return.json)
uses the title menu to open Options before Continue. The selected tutorial
choices are 3, 4, 5, 6, and 8, counting from zero. Procedure 1480 enters
the tutorial scene at poll 1492. Both traces run the native Otenko controller,
its scripted curve, animation phases, and teardown. Leave Options after the
last chapter and Continue to 2201. Both engines restore the field player
with 160 life at poll 9399. The closing poll 9480 observes the same player
position and three scene actors. The paired traces cover the motion and
animation branches selected by those chapters. The ranked palette fade
handlers require a separate witness.

## Octopus capture and release at the helm

[Octopus hold](../tools/portcov/recipes/bank0044-octopus-hold.json)
starts among three Octopuses in the third ship's helm room at story 139.
Sword hits defeat instances 56472 and 56482, then lower instance 56492
from 266 to 142 HP. The last Octopus grabs the player. The first held
tick that changes life is poll 4914, from 320 to 313. The player drops to
159 life during the hold and lands at (2176, 512, 1920) with 143 life
after the throw. At closing poll 5193 the same live Octopus has 142 HP.
Both engines agree on the nine checked observations and enter the
native capture, hold, throw, release, and defeat callbacks.

[Third ship passage](../tools/portcov/recipes/bank0044-third-ship-passage.json)
starts over from the same checkpoint and takes the western route past
the Octopuses. The helm event advances story from 139 to 140 at poll
2550. The route crosses the deck cannon scene 4859 and enters the bow
in 4868 at poll 3559. Both engines close there at poll 4493 with the
player at (2688, 768, 634) and 309 life. This route also enters
`Octopus_WaitThenResetPhase` and `DeckCannon_DestroyCannon`.

[Nidhoggr deck arrival](../tools/portcov/recipes/bank0044-nidhoggr-deck.json)
continues the passage by walking to the far side of the bow trigger in
4868. The event takes the player to 4906 at poll 7283. At poll 8889 the
cutscene instance 203 has 4,000 HP. Story advances from 142 to 143 on
the next poll. A live instance, 243, appears after the scene reset with
6,609 HP and damages the player at poll 9429. The same Nidhoggr is present
at closing poll 10755 with the player alive at 79 life. The paired trace
includes `Nidhoggr_CreateCutscene`, `Nidhoggr_UpdateArrival`, and
`MessageActor_WaitForState3E`.

## Nidhoggr deck cannon hit

[Cannon hit](../tools/portcov/recipes/bank0045-cannon-hit.json) starts in
the live arena and swings at the center deck cannon. Its shot hits
Nidhoggr instance 52 at poll 1808. The second tracked part falls from
291 HP to zero and the boss's total falls from 6,609 to 6,318. The
player keeps 320 life through the neutral closing poll 1936. The
paired trace enters `DeckCannon_OnProjectileCollision`,
`Nidhoggr_ReceivePartContact`, and `Nidhoggr_HidePartWithExplosion`.

[Second-phase cannon hit](../tools/portcov/recipes/bank0045-nidhoggr-phase-two-hit.json)
uses the center cannon for three parts, then the cannon at z = 3200 and
the center cannon for the last two. All nine part HP values are zero at
poll 2861, with total boss life at 5,154. The second phase restores all nine
parts to 291 HP at poll 3339. A shot from the cannon at z = 3200 takes out
two of those parts at poll 3531. Both engines close at poll 3558 with the same
instance at 4,572 HP and the player alive at 102 life. The paired trace
includes `SceneAnimation_UpdateSlotSequenceSixReveal`,
`SceneAnimation_UpdateSlotSequenceSixHide`, and `Nidhoggr_UpdateSecondPartPhase`.

## Bronze Armor defeat

[Bronze Armor victory](../tools/portcov/recipes/bank0004-bronze-victory.json)
follows the live approach into 2803 at story 23. Instance 94 starts with
360 HP. Sword attacks reduce it to 36 HP at poll 4027, then zero at poll
4219. Both engines remove the armor from the registry at poll 4289 and
advance to story 24 at poll 4349. The player closes at poll 4945 with
95 life. The paired trace includes `Armor_UpdateAction15` and
`Armor_FinalizeDefeat`.

[Sealed Prison release](../tools/portcov/recipes/bank0004-seal-release.json)
continues from the Bronze Armor victory. The northern exit leads to 2814.
The Boy in Blue Poncho cutscene plays in 2823 at story 25, then the player
returns to 2814 at story 26. Otenko reappears in 2823 at story 27. The
player is absent while Sabata's cutscene plays in 2824 at story 29. Both
engines restore the player and Otenko in 2823, then reach story 30 at
poll 14263. The player closes with 95 life at poll 14361. The paired
trace includes `Otenko_UpdateAnimation22`, `Otenko_PlayAnimation12`,
and `MessageActor_WaitForState3C` and `MessageActor_WaitForState3D`.

## Flame Armor defeat

[Flame Armor victory](../tools/portcov/recipes/bank0039-flame-victory.json)
starts outside the arena at story 127. After entering 4579, instance 94
appears at poll 1894 with 1,482 HP. Open with sword attacks and bring
it down to 900 HP.
Use a healing item and switch the Gun Del Sol to Frost during the
fight. The boss crosses zero HP at poll 7365 and leaves the registry
at poll 7434. Both engines advance to story 128 at poll 7494 and finish
at poll 7703 with the player at (2529, 512, 2567) and 280 life. The
paired trace enters `Armor_UpdateDefeatSequence`, `Armor_FinalizeDefeat`,
and `Armor_DestroySpriteColliders`.

## Pirate Island rope transit

[Rope transit](../tools/portcov/recipes/bank0042-rope-transit.json)
leaves the Cloud Armor approach through 4771 and enters 4767. The first
rope lifts the player to y 1192 as the scene changes to 4716 at poll
2853. The second rope repeats the lift and enters 4711 at poll 3283.
Both engines reach the neutral closing poll 3384 at (1152, 512, 1146)
with 280 life and story 131. This route also enters `Screamer_Create`
and `Screamer_Destroy` on both engines.

## Cloud Armor defeat

[Cloud Armor finish](../tools/portcov/recipes/bank0042-cloud-finish.json)
starts on the eastern side of scene 4729. Cross the eastern ramp and
the saved block arrangement, then follow the western ramp to the
southern exit. In 4787, instance 89 appears with 1,520 HP at poll
2821. Use the Earth lens and a healing item during the fight. The
boss crosses zero HP at poll 5756 and leaves the actor registry by
poll 5825. Story advances to 132 at poll 5885. Both engines finish at
(1761, 512, 1951) with 280 life at poll 6564. The trace witnesses
`Armor_UpdateStrafeFaster`, `Armor_UpdateDelayedTrackingModeThree`,
and `Armor_UpdateRandomFlankAction42`.
