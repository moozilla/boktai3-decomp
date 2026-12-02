# Reviewed outcomes for the recorded port movies

Tags: #port #coverage #tooling #menu #hardware

Start both engines with the recipe's battery, RTC and solar inputs. The
checkpoint recipes reuse the video-frame and independent pad-poll recordings
from `port/tests/verify-movies.json`. The bank builder generated all 83
batteries. The archived b40, b44 and t77 retain their controller and sensor
runs. A movie's reviewed outcome binds expected state to zero-based input
polls. The last check is at the closing poll. The port observes the guard
fields at `Input_UpdatePadStates` (08219B24), and the original ROM samples
the same fields through the harness's `tickdump`. Both still run the full
versioned projection and entry tracing.

## Checkpoints and route outcomes

| Movie | Closing poll | Observed outcome |
|---|---:|---|
| Sealed Prison, San Miguel, world map, Ancient Tree, White Forest, Pirate Island, Dark Castle, Lost Paradise and credits | 1841 each | Continue from title to the named destination with the reviewed story and saved life. Field checkpoints also confirm live player life and position. |
| Ancient Tree inventory | 1750 | Inventory page 1 accepts input through callback 0816FCD0, with cursor at 32. |
| Lifeless Town swords | 2049 | Page 4 opens, its equipment cursor moves from 0 to 1, and the field HUD resumes. |
| Lifeless Town after Armor | 2201 | The distinct checkpoint reaches the same equipment selection and return sequence. |
| Lifeless Town soft reset | 3373 | Title scene 1430 is observed after the reset chord. Continue restores scene 3091, story 43, life 140 and the pre-reset position. |
| t77 erased intro | 1735 | A new game starts and reaches scene 6551 with story 1. |
| t77 Sealed Prison | 16320 | The dream in scene 6554 advances story from 1 to 2. Sealed Prison then loads with live player HP 50. |
| t77 full | 732877 | The uncut controller and sensor stream reaches Hresvelgr's room, scene 3588, at story 82 and player HP 75. |
| b40 | 205651 | Scene 3931 advances from story 97 to 98. The run reaches story 99 and returns from 3949 to 3938. |
| b44 | 212210 | The sliding-door route from White Forest scene 3949 reaches room 3955 with story 99 and life 55. |
| Nidhoggr approach | 1863 | The 0045 smoke sequence followed by Up produces a contact hit in scene 4906. Player HP falls from 320 to 274. |
| Nidhoggr duel exchange | 2398 | Checkpoint 0046 reaches the live duel in scene 4915. The first sword hit lowers boss HP from 1198 to 1071. The closing hit lowers player HP from 245 to 211. |
| Nidhoggr gun selection | 2443 | Quick Change selects gun slot 8 from sword slot 0. Shots from the arena edge leave energy at 230, down from 250. |
| Ratatosk arena opening | 5348 | Checkpoint 0064 leads through scene 5952 to the arena in scene 5965 at story 170. Ratatosk's opening hit lowers player HP from 410 to 372. |
| Bronze Armor exchange | 3770 | Checkpoint 0004 leads through the north door into scene 2803 at story 23. Armor hits the player, and a sword hit lowers the same Armor actor's HP from 360 to 344 at poll 3752. |
| Hresvelgr lift and opening | 4167 | Checkpoint 0022 leads up the ramp and through the Ancient Tree lift into scene 3583, then to scene 3588 at story 82. The opening hit lowers player HP from 220 to 200. |
| Pirate Island guarded Skeleton | 4375 | A fork of the 0042 eastern route stops in scene 4695 to fight the guarded Skeleton. The first sword hit lowers its HP from 418 to 293. The reply lowers player HP from 223 to 198. |
| Pirate Island eastern decks | 4596 | The checkpoint 0042 rope movie continues through scenes 4679, 4683, and 4695 to the east deck of scene 4704 at story 131 and player HP 248. |
| Vanargand head ending | 4169 | Checkpoint 0084 runs the Vanargand head scene in 6323, advances story from 189 to 191, and returns control in scene 6587 with player HP 460. |
| Otenko best-ending dialogue | 4470 | Checkpoint 0085 plays the best-ending dialogue in scene 6612 and advances story from 192 to 193 on entering scene 6616. |
| Title Otenko tutorial | 2320 | Checkpoint 0000 opens Direction and Tilt from Options, plays the tutorial in scene 1480, returns to Options, and continues to the garage in scene 2201 at story 64. |
| Trinity before the Ancient Tree Count | 5180 | Checkpoint 0026 reaches Trinity’s dialogue from the north exit of scene 6211. The dialogue advances story from 86 to 87 and loads scene 6231 with player HP 200. |
| Lost Paradise story dialogue | 3508 | Checkpoint 0069 reaches the story dialogue in scene 6138 at story 184 and closes after the dialogue advances to story 185. |
| Vanargand at Lost Paradise | 9751 | Checkpoint 0069 leads to scene 6165 at story 187. A sword hit reduces Vanargand's HP from 8004 to 7762, and a later attack reduces player HP from 460 to 436. |
| b40 Dark Trance in sunlight | 5907 | A White Forest fork changes the solar reading at frame 5720 and enters Dark Trance. The native sunlight effect lowers player HP from 220 to 212 in scene 3865. |
| b40 Storage equipment | 9050 | The scene 2538 native Storage menu opens the equipment category, selects an entry for transfer, opens and cancels its sort prompt, and returns to scene 2537. |
| b40 Frost and Axe exchange | 86597 | The b40 fork collects Frost, advances story to 101, and enters scene 3998. Its first sword hit lowers Axe HP from 900 to 833, and the closing hit lowers player HP from 52 to 39. |

The b40 and b44 battery is derived from checkpoint 0029 by replacing its
invalid solar calibration word with 230 before boot. The altered bytes are
digest-pinned and both engines load them. These two replays and the archive
recipes that use the same header edit are staged-on-both evidence. The
checkpoint recipes and Nidhoggr approach use ordinary checkpoint batteries.
The Nidhoggr interval enters `Player_ApplyContactResponse` (0813B1EC),
`Player_UpdateContactKnockdown` (08145828) and `DamageNumberDisplay_Show`
(080472A4) after the original smoke interval. The four ranked Nidhoggr
sequence targets remain unobserved. The gun interval enters
`PauseMenu_ApplySelectedEquipment` (08168CC4) and
`Player_SpawnSelectedAttackProjectile` (0814DFDC). The player reaches the
arena edge at x 3871 while the targeted parts stay around x 2900. The melee
approach stops at the edge and the tested gun route leaves total boss HP at
6609. A shot or approach that reaches an active part is still needed to
exercise its reaction.

Checkpoint 0046 starts at the live Nidhoggr duel in scene 4915, after
the preceding form in scene 4906. Up+Right approaches its damage
collider. The selected sword hit reaches
`NidhoggrDuel_OnDamageCollision` (08029870) at poll 2318.
Both engines observe boss actor 53 drop from HP 1198 to 1071 at
poll 2319. The replay closes at poll 2398 in 0.070 minutes with
the boss at HP 817 and player HP 211. The other three ranked duel
callbacks remain unwitnessed.

The Ratatosk battle in scene 5965 gives a separate route from the dream
appearance in t77. The ordinary checkpoint replay reaches
`Ratatosk_UpdateCombatMode` (081F9B54) and `Ratatosk_UpdateRadialSummonAttack`
(081F3C68) ahead of the reviewed hit. Its paired replay took 0.156 minutes.
The four ranked point-selection callbacks remain unwitnessed. The observed
opening stays in the first health phase with boss HP 4040.

The Bronze Armor battle uses checkpoint 0004, before the arena. The
frontier's checkpoint 0005 starts after the fight. Both v3 streams observe
Armor actor 94 losing HP on the same poll. The interval reaches
`Armor_UpdateFacingAction6` (081854DC), `Armor_ReceiveColliderContact`
(0818B7AC) and `Armor_UpdateBehaviorAfterContact` (0818B2A0). The paired
replay took 0.104 minutes. The four ranked Armor attack callbacks remain
unwitnessed.

The Hresvelgr recipe starts before the lift. From the east end of the ramp,
Up+Left walks toward the lift and raises player Y from 256 to 512. This
crosses a step the map planner treated as disconnected. The paired recipe
reaches `Hresvelgr_Create` (081A3270) and
`Hresvelgr_ApplyContactDamage` (081A1EFC) in 0.120 minutes. It supplies a
short witness for the native route also taken by t77. The four ranked
Hresvelgr callbacks remain unwitnessed.

The Pirate Island eastern-deck recipe extends the bank fan-out lane's
`bank0042-rope-transit` input through four native doors after the final
rope landing in scene 4711. It closes in scene 4704 at story 131 through
poll 4596 in 0.124 minutes. The east entrance is separated from Trinity's
cutscene trigger by the room terrain. The native room setup places
Trinity at story 135 from entrance 8 or 9. The two ranked animation
messages in cutscene 81 remain unwitnessed.

A fork of the eastern route stops in scene 4695 to approach the
category-6 Skeleton. Both engines enter
`Skeleton_TryBeginGuardedAttack` (080B6618) at poll 4332. The exchange
observes the same actor 43762 take the sword hit at poll 4357 and
closes at poll 4375 in 0.117 minutes. The other three ranked Skeleton
targets remain unwitnessed.

The Vanargand head recipe extends checkpoint 0084 through the native
ending sequence. The head enters `SceneMover_InterpolateScreenX`
(081EEE34) at poll 1990 while scene 6323 is active. Both engines advance
to story 191 and load the playable scene 6587 through poll 4169 in
0.119 minutes. The other three ranked head callbacks remain unwitnessed.

The best-ending replay extends the checkpoint smoke movie from 0085.
Cutscene 145 in scene 6612 sends kind 5 message 18 to Otenko, selecting
command state 24. Both engines enter `Otenko_UpdateAnimation21`
(081CEB58) at poll 4254 and reach scene 6616 at story 193 before the
closing check. The replay took 0.121 minutes. The other three ranked
Otenko callbacks remain unwitnessed.

The title tutorial branches from the checkpoint movie before title
selection. It enters Options, chooses Direction and Tilt, lets the
tutorial finish, and returns to the title. The normal Continue path
then closes in the garage. Both engines reach
`TutorialOtenko_EnsureController` (081EA730),
`TutorialOtenko_BeginAnimationPhaseOne` (081E4560), and
`TutorialOtenko_BeginAnimationPhaseThree` (081E46A0). The paired replay
took 0.064 minutes. The four ranked palette-fade callbacks remain
unwitnessed in the tested tutorial choices.

The Ancient Tree Count approach extends the checkpoint smoke movie from
0026. The north exit of scene 6211 starts cutscene 38 at story 86. Its
kind 5 message 76 selects command state 61 for Trinity, which in turn
selects animation state 59. The paired replay enters
`StoryCharacter_UpdateAnimation15State` (081C785C) at poll 4141 and
matches through its transition to story 87 in scene 6231. It took
0.128 minutes.

The Lost Paradise dialogue prefix closes independently before the
Vanargand battle. It reaches `SceneCharacter_StartTimedState14`
(081CC700) at poll 2456, `SceneCharacter_WaitForTimedState15` (081CC72C)
at poll 2923, and `SceneCharacter_WaitForTimedState16` (081CC760) at
poll 3109. The prefix matches through the story transition at poll 3508
in 0.091 minutes. The ranked walk-target command remains unwitnessed.

The t77 dream spawns Vanargand with variant 0. The initializer skips
registration of its damage part for that variant. Extending the Lost
Paradise movie from checkpoint 0069 reaches the variant 1 encounter in
scene 6165 after the dialogue in scene 6160. Both engines enter
`Vanargand_OnPartContact` (081A6EF8) and observe the first damage on actor
278 at poll 9632. The recorded exchange closes at poll 9751 after the
player takes damage. The strict replay took 0.255 minutes. The part
trigger, mode 13 and paired selection script remain unwitnessed.

The White Forest Dark Trance recipe keeps b40 through video frame 5719
and changes the solar reading to 64 at frame 5720. It activates the
native Dark Trance ability with a full gauge. Both engines enter
`Player_AccumulateAction` (081412C0) at poll 5840 and
`Player_EmitPeriodicEffect` (081412A4) at poll 5848. The sunlight damage
agrees through poll 5907 in 0.150 minutes. The recipe inherits b40's
staged battery and keeps the sensor change in its movie. The other two
ranked resource predicates remain unwitnessed.

The equipment Storage replay keeps b40 through poll 8700.
It uses the native E02E menu in scene 2538, selects the equipment
category, and takes the transfer and sort confirmation paths. Both
engines enter `Storage_FindEquippedItemSlot` (081BDA10),
`MenuPanel_IsEntryAvailable` (081BDA44), `MenuPanel_IsEntryEmpty`
(081BDAA8), and `MenuPanel_ShowDescription` (081BDC34). The return to
scene 2537 at story 95 and player HP 220 closes the interval at poll
9050. The strict replay took 0.231 minutes and inherits the staged
battery from b40. The closing observation verifies the field return.
The menu entries independently establish the ranked paths.

The Axe movie forks b40 after the two enemy defeats in scene 3984.
It collects the Frost lens in that room and equips it through the pause
menu. One shot destroys the fireball over the switch in scene 3955 and
the ensuing track cutscene advances story to 101. Scene 3972 then opens
its north corridor while the Axe room-clear flag remains unset. The
checkpoint 0030 approach reaches the same corridor with that flag already
set. In the b40 fork both engines enter `Axe_OnBodyContact` (080F75C0)
at the first sword hit. Both see actor 52478 lose 67 HP at poll 86558.
The paired replay took 2.146 minutes. The two other ranked contact
callbacks and the offset approach remain unwitnessed.

## t77 boot fixture

The original t77 recipe with implicit cartridge state first splits at poll
1632, source port frame 1648, at scene 1470. Keys are neutral. The story
word is -1 on the port and 0 in the ROM. This is a difference in the battery
initialization policy. The anonymous EEPROM in this mGBA build initializes
the first 512 bytes to FF and leaves the rest zero when changing to the
larger EEPROM type without a backing file. The port initializes the entire
EEPROM to FF. The earlier instrumentation observed a read from EEPROM block
146 into the active script variable bank just before the differing poll.
The two engines from an explicit 8 KiB erased battery
both report story -1 at poll 1632 and reach scene 6551, story 1, at the
reviewed closing poll 1735. The input runs and clock are identical.

`auto/t77-implicit-intro-control` preserves the original no-battery input
through the first differing poll. Use `--only '^auto/t77-implicit-intro-control$'`
to reproduce it. Use
`--only '^auto/t77-erased-intro-outcome$'` to replay the erased-EEPROM control
with the reviewed endpoint. The explicit erased battery is generated from
its policy and digest without any private battery file.
The independently complete `auto/t77-sealed-prison-outcome` checks through
zero-based input poll 16,320. The complete `auto/t77` now uses the same
erased battery. Its archived controller, skipped-poll and solar runs are
unchanged.

## Verification

The 13 checkpoint recipes passed independent `portcov-v3` replays in
0.059–0.115 minutes each. The erased t77 intro passed in 0.056 minutes and
the implicit control diverged in 0.052 minutes. The Sealed Prison prefix took
1.269 minutes. The Nidhoggr approach and gun selection took 0.089 and 0.071
minutes. Complete v3 outcome replays passed in 11.372 minutes for b40,
13.778 minutes for b44 and 20.517 minutes for t77. The short implicit
t77 control reproduced the startup split in 0.046 minutes.

The observer tests reject an omitted closing check, a wrong ROM value, an
absent state owner and an incomplete ROM dump. An end-to-end negative control
changed the expected sword cursor from 1 to 2 at poll 1950. The ordinary
projection agreed through the closing poll and the outcome check rejected
the interval. Paired-address totals and overlap with lane 1 belong to the
combined ledger rerun.

Sparse outcome sampling records the reviewed polls alone. The Bronze Armor
outcome dump fell from 50,180 to 78 bytes and the t77 Sealed Prison dump fell
from 408,408 to 112 bytes. Both before-and-after runs produced byte-identical
continuous projection and execution maps. The ROM harness also verified that
three selected input polls matched the corresponding rows from a range dump.

[Recipes](../tools/portcov/recipes) · [Verifier](../tools/portcov/README.md)
