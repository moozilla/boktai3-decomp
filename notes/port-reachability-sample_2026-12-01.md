# December 1 port reachability sample

Tags: #port #coverage #tooling #scripts

The frozen population is every row of the baseline coverage ledger with
`in_progress=yes` and an empty `port_recipes` column. It contains 4,963 C
inventory addresses. The exact input revision, ledger SHA-256, and draw seed
are pinned in [reachability_sample.py](../tools/portcov/reachability_sample.py).
The tool can regenerate either the draw or the full address list after the
ledger is refreshed. The baseline frontier includes six unentered
assembly-only addresses outside this population. Its SHA-256 at the same
revision is
`820b6ed57bf84849be5e17f501ff60c6228869c0f75ff912392400393fdcca87`.

```sh
build/venv/bin/python tools/portcov/reachability_sample.py
build/venv/bin/python tools/portcov/reachability_sample.py --frame
```

The ledger's subsystem categories are the strata. Draw one address in each
stratum by taking the minimum SHA-256 of the UTF-8 seed, category and
uppercase eight-digit address separated by NUL bytes. Search in ROM order.
The small draw gives every stratum representation within one shift.

Each address gets up to **five minutes of elapsed search time** from the
first targeted source or runtime probe, including targeted replay. Prepare
shared tools, generate the frozen draw and collect its existing frontier rows
before opening the searches. End a search on a reproducible witness, a
demonstrated missing prerequisite, or at the deadline. Record the concrete
trigger, first blocking prerequisite or last tested lead. A static route with
no verified trigger or prerequisite stays unresolved. The original draw stays
in the denominator.

Count a witness when a committed recipe reproduces the target body entry and
a reviewed closing outcome on both engines. Record any port-only entry or
observed split as a diagnostic. The weighted discovery fraction is
`sum(stratum_size * witnessed / drawn) / 4963`. It describes discovery under
this search budget, and the coordinator's rerun determines agreement credit.

| Stratum | Uncovered | Address | Function | Result |
|---|---:|---|---|---|
| Minigames | 89 | 0801D9F4 | `ResultTutorial_BlinkScore` | Unresolved |
| Link and wireless | 443 | 08036568 | `Wireless_UpdateParentUniSession` | Known dependency |
| Menus, HUD and dialogue | 602 | 08062190 | `Shop_TickMoveSelection` | Witnessed |
| Monsters | 520 | 0818AFEC | `Armor_UpdateContactBoost` | Witnessed |
| Bosses | 385 | 0819E078 | `Hresvelgr_UpdateActionTwentyEightRequest` | Known dependency |
| Effects and presentation | 708 | 081D427C | `PaletteTransition_BlendSelectedBanks` | Witnessed |
| Field objects and hazards | 331 | 081FE9B0 | `sub_081FE9B0` | Unresolved |
| Engine core | 249 | 0821AF04 | `Script_RestoreContext` | Unresolved |
| Hardware, time and save | 70 | 082281CC | `SaveData_IsHeaderValid` | Known dependency |
| Scene actors and NPCs | 961 | 08237BAC | `ActorGlyphTrail_HideParticles` | Known dependency |
| Player | 393 | 0823F56C | `Player_UpdateChargedDashAttack` | Known dependency |
| Libraries | 212 | 0824A5D0 | `__subsf3` | Unresolved |

**3 witnessed, 5 known dependencies, and 4 unresolved** among the
12 draws. Subsystem-weighted discovery was **36.87%**
(1,830 / 4,963 in the weighted calculation). Each stratum
had one draw, so the per-stratum estimate is either zero or one and the
sample cannot estimate within-stratum variability. The weighted fraction
describes this search exercise. The coordinator's combined replay determines
the change in game coverage.

## Search evidence

The original listings, scripts and independent local probes supplied the
following dispositions. See the individual recipes below for the three witnesses. Each matched
in a local replay with the ledger worker's expanded `portcov-v2` observer
from ab2c265829.

| Address | Status at cutoff | Evidence and next lead |
|---|---|---|
| 0801D9F4 | Unresolved | Scene 2129 runs procedure 2129, which schedules EF6F. The native tutorial table at 0824DBC0 selects the sampled function at step index 14. Both separate boots of the edited bank 0017 entered it 98 times, at frames 3944–4041, before the deadline. The port also observed return to scene 2126 at poll 5037. Full projection replay began three seconds after the deadline and matched through poll 5288, including both original entries. This staged replay remains outside the budgeted numerator. |
| 08036568 | Known dependency | Scheduler path 080369BC → 080367B4 enters it only for parent mode with `sessionMode=1`. Candidate setup 080359E4 sets mode 1 only after UNI send setup succeeds. The RFU SDK rejects its send mask when there are no connected child slots. The setup has no inbound ROM branch or literal pointer in the baseline scan. A connected RFU child is necessary for this candidate path, and the registration path to that setup remains open. |
| 08062190 | Witnessed | Ordinary checkpoint 0017 selects the Accessory Shop through the San Miguel town map. Down, A, A selects repositioning. Right, A enters the swap transition. B returns to shop floor 2052. The committed movie matched projections through closing poll 2399, where both players were at (896, 256, 1152). Paired entries include 08062190 and 08062324. |
| 0818AFEC | Witnessed | Ordinary checkpoint 0039 reaches scene 4579 through its native door, where GCL 4575 → 4576 → 1634 spawns variant 6. A B attack that leaves the guard intact enters the sampled body. |
| 0819E078 | Known dependency | Actual trigger table begins at 08611DF4. Phase 0 needs initializer keyword D=1 or a cutscene command 0 to Hresvelgr's C077 receiver. Scene 3583 calls 1681 with the fourth argument 0, and its edited-battery probe reached phase-1 sibling 0819E0BC. Bank 0023 starts the fight's primary behavior. All original C077 creators omit D or forward the one observed 0, and director tables 34 and 35 send C077 commands 19, 1 and 26. No observed stock input supplied the phase-0 prerequisite. |
| 081D427C | Witnessed | Ordinary bank 0066 already has Monster Book entry 62 unlocked. Its display config selects the fade callback. Open the book in scene 2294, navigate to entry 62 and wait through the descriptor swap. The fade switches descriptors before the player exits the book. |
| 081FE9B0 | Unresolved | The body reads a configured sun-orb slot's kind and has no direct inbound branch, literal pointer, or GCL registry entry in the scanned baseline. A native run from 0064 through scenes 5948 → 5952 → 5965 created the Ratatosk-side manager and matched through 8,554 input polls including the opening battle. Directional approaches, repeated B inputs and idle combat produced no entry to the sampled getter. |
| 0821AF04 | Unresolved | The paired saver at 0821AEDC and restore body have no inbound branch, literal address or GCL registry entry in the scanned baseline. The ordinary 0010 reset movie reached Script_InitRuntime and Script_LoadScript both before and after soft reset. Script_RestoreContext stayed absent through 3,374 paired polls. The observed load path resolves the startup script banks directly. |
| 082281CC | Known dependency | Registry key ED2E resolves to this body. A port-only testbench command at TaskSystem_RunFrame entered it once and returned 1 on the unmodified 0002 header with magic 369F. The startup script's main block and procedure body have no ED2E literal, and the original EEPROM load never uses that entry. The missing prerequisite for a paired witness is a native ED2E caller or a reviewed dual-engine registry-command boundary. |
| 08237BAC | Known dependency | Player cue 25 creates the glyph during its aim-hold sequence. Cue 26 must leave its owner in motion 3, phase 5 when the glyph task runs. Across all 240 director tables, no player receiver gets cue 25 or 26. A port-only call to AimEnd at scheduler entry skipped phase 5 before the glyph update. Calling it once on exit from PlayerCue_UpdateAim, while the glyph was live, let its next update enter the sampled hide callback. A paired cue injection or an original producer for both cues is missing. |
| 0823F56C | Known dependency | 0823AA28 installs the sampled handler only for action kind 0x30. The link actor's ordinary setup gets the action record from an available `gLinkSession` slot. Linked reset passes a default with kind 0, and the separate script slot setter 0824372C has no inbound branch or literal pointer in the baseline. A live linked player with the right action record and the route that selects it are needed. |
| 0824A5D0 | Unresolved | The wasm trace manifest identifies this as the original libgcc body. The raw ROM had no even or Thumb-tagged pointer, and a direct Thumb long-branch and ARM branch scan returned no caller. The matched single-precision unit kept the complete compiler library object. The game's explicit single-precision uses found in source convert a wireless score flag and supply no subtraction trigger. |

## Accessory Shop move selection (08062190)

[Ordinary controller movie](../tools/portcov/recipes/reachability-accessory-shop-move.json).
Continue checkpoint 0017 on each engine. Its battery is reproduced by
`tools/assets/saves.py bank --make` from the translation bank's San Miguel
checkpoint. On the town map, select the Accessory Shop, follow the diagonal
path to the counter, and use A to open the shopping panel in scene 2053.
Press Down to select the second mode, then A twice to start repositioning.
Move Right, press A to begin the swap transition, and back out to the shop
floor.

The required closing observation at zero-based poll **2399** is scene **2052**,
story **64**, saved and player life **49**, player position **(896, 256,
1152)** and sampled controller mask **0**, with game state, variables and
player present. The port first entered move selection at poll **2124** and
the swap transition at poll **2160**. The independent ROM execution map
contains both original entries and the projections matched through the
closing poll. The closing outcome is the return to the shop floor.

## Flame Armor contact (0818AFEC)

[Ordinary controller movie](../tools/portcov/recipes/reachability-flame-armor-contact.json).
Continue checkpoint 0039 reproduced from the translation bank's pre-fight
Pirate Island checkpoint. Walk through scene 4572's north door to scene
4579, advance the introduction with A, and approach the Flame Armor
using Up+Right. Attack twice with B.

Procedure 4575 calls 4576 while story is below 128. Procedure 4576
calls 1634, whose ordinary branch for this checkpoint spawns Armor
variant 6. Both engines observe actor type `0x80000006`. If the Armor
survives contact without its guard breaking, the variant-6 and variant-7
cases in `Armor_UpdateBehaviorAfterContact` share the sampled function.
All three bodies, starting with `Armor_ReceiveColliderContact`,
entered in the port at zero-based poll **2683** and appear in the
independent ROM execution trace.

The required closing observation at poll **2700** is scene **4579**,
story **127**, position **(2495, 512, 2622)** and controller mask **0**.
Game state, variables and player are present, with saved and player
life **256**. Both life samples dropped from **268** to **256** at poll
**2695** after the sampled entry. The expanded `portcov-v2` projection
also matched at all 2,701 polls. The single Armor combat task (ID 94)
fell from **1,482 HP** at poll **2682** to **1,335 HP** at **2683** on
both engines, and retained **1,335 HP** at the closing poll.

## Monster Book palette transition (081D427C)

[Ordinary controller movie](../tools/portcov/recipes/reachability-monster-book-palette.json).
Continue checkpoint 0066 from the translation bank's San Miguel visit after
Dark Castle. It already has zero-based Monster Book entry 62 unlocked. On
the town map, enter the library and approach the Monster Book counter to
open scene 2294. In the book, tap L five times, then Up to wrap from the
first row to entry 62. Open details and let the display animate. Press B
twice to return to the library floor.

The display's config for entry 62 selects `PaletteTransition_UpdateFade`.
The port first entered the sampled blend body at zero-based poll **2307**
and then entered `SceneDisplay_SwitchToAlternateDescriptor` at **2370**.
The independent ROM execution map contains both original entries. The
required closing observation at poll **2687** is scene **2293**,
story **175**, player position **(640, 256, 2176)** and controller mask
**0**, with game state, variables and player present and both life
samples **440**. The projection matched through that return to the
library floor.

## Frontier follow-up — Nidhoggr deck cannon

[Ordinary controller movie](../tools/portcov/recipes/reachability-nidhoggr-cannon-contact.json).
Continue bank checkpoint 0045 from the translation bank's Nidhoggr
Form 2 checkpoint. The GCL scene setup places a deck cannon at
(3968, 256, 2688) in scene 4906. Approach it from the east and use B to
strike it. The cannon fires at zero-based poll **1734**.

One hit entered `Nidhoggr_ReceivePartContact` (**08193874**) at poll
**1766**. Nidhoggr combat task 52 lost **291 HP** and the second slot in
the versioned part order went from **291** to **0**. At **1767** the port
entered `Nidhoggr_HidePartWithExplosion` (**08191508**). The ROM
execution map contains both original entries.

The `portcov-v2` replay matched through closing poll **1795**, where
task 52 had **6,318 HP** and the second slot remained at **0 HP**. Scene
**4906**, story **143**, saved and player life **320**, player position
**(4127, 256, 2688)**, and sampled keys **0** matched. This follow-up is
outside the frozen draw.

### Nidhoggr second phase

[Ordinary controller movie](../tools/portcov/recipes/reachability-nidhoggr-phase-two.json).
Continue checkpoint 0045 and start with the middle cannon hit above.
Move between the three deck cannons and use timed B strikes. At polls
**1766**, **2087**, **2525**, **2862**, and **3030**, hits destroy each of
the five first-phase targets in turn. Combat task 52 falls from **6,609**
to **5,154 HP**. At poll **3491** the second-phase reset restores all
nine part slots to **291 HP** each while total HP stays at **5,154**.

The original execution map contains all four functions listed for this
group in the frontier. Their first port polls are **3583** for
`SceneAnimation_UpdateSlotSequenceSixReveal` (08190FA8), **3633** for
`SceneAnimation_UpdateSlotSequenceSevenEffect` (0819117C), **3669** for
`SceneAnimation_SetSlotFrameTwenty` (0819111C), and **3719** for
`SceneAnimation_UpdateSlotSequenceSixHide` (0819105C). The replay matched
under `portcov-v2` through poll **3773** in scene **4906**, story **143**,
saved and player life **274**, position **(4195, 256, 3200)**, keys **0**,
and all three presence bits set. The nine parts still have **291 HP**
each and both grouped-health pools have **1,231 HP** each.

## Extended search — Solarsmith tutorial (0801D9F4)

[Ordinary controller movie](../tools/portcov/recipes/reachability-solarsmith-tutorial.json).
Continue the unmodified bank checkpoint 0017. Tap L twice on the San
Miguel town map to select the Solarsmith workshop, then press A. Walk up
to the first notice and press A near it to open the workshop dialogue.
Use the “About SOLARSMITH” options and select “Method” to start the native
tutorial. Advance with A until it returns to the workshop floor.

The port entered `ResultTutorial_CreateTask` (**0801DFB8**) at poll
**2101**, `ResultTutorial_BlinkScore` (**0801D9F4**) at **4440**, and
`ResultTutorial_Close` (**0801DBD8**) at **5515**. The independent ROM
execution map contains all three original entries. The `portcov-v2` replay
matched through closing poll **5653** in scene **2126**, story **64**,
saved and player life **49**, position **(640, 256, 1408)** and keys
**0**, with game state, variables and player present. The search and
replay for this controller movie took place after the registered cutoff.

The same committed movie also witnesses the four named tutorial
frontier callbacks. A fresh `portcov-v3` replay entered
`ResultTutorial_SlideMarkerIn` (0801D208) at poll **2340**,
`ResultTutorial_BlinkPlayer` (0801D264) at **2362**,
`ResultTutorial_BlinkTarget` (0801D2E4) at **2520**, and
`ResultTutorial_MovePlayer` (0801D354) at **2701**. The ROM execution
map contains all four, and the comparison agrees through poll 5653.

## Frontier follow-up — Ratatosk's first health threshold

[Ordinary controller movie](../tools/portcov/recipes/reachability-ratatosk-first-threshold.json).
Continue checkpoint 0064 at the Dark Castle entrance. Climb north in
scene 5948, advance the route dialogue in 5952, and enter the native
Ratatosk encounter in scene 5965. Follow the boss with directional inputs
and strike with B as it comes within reach.

Combat task 138 starts with **4,040 HP**. The hit at poll **8311**
brings it from **2,850** to **2,731 HP**, below the first phase threshold
of **2,777 HP**. At poll **8315** the port first enters
`Ratatosk_GetPlayerOffsetFarthestFromSelf` (081F3130), which also appears
in the independent ROM execution map. At closing poll **8397** the
`portcov-v2` comparison agrees on scene **5965**, story **170**, both
life values **61**, player position **(2146, 512, 1585)**, keys **96**,
and all three presence bits. Ratatosk still has **2,731 HP** and has
moved to **(1632, 512, 1955)**.

### Ratatosk retreat and sun-orb selection

[Ordinary controller movie](../tools/portcov/recipes/reachability-ratatosk-sun-orb.json).
Use the same checkpoint and castle route with tighter B timing during
the fight. Hit the boss below the second health threshold without
ending the encounter. The original execution map and port trace both
contain all four frontier examples.

| Port first poll | Function |
|---:|---|
| 7439 | `Ratatosk_FindPointFarthestFromPosition` (081F3084) |
| 7504 | `Ratatosk_GetPlayerOffsetFarthestFromSelf` (081F3130) |
| 9734 | `Ratatosk_FindPointNearestReference` (081F2F64) |
| 9977 | `Ratatosk_FindPointNearestPlayer` (081F2F38) |

Both engines enter the orb creation and rise bodies (081FE760 and
081FEA80) at the reference selection sequence. The required closing
observation at poll **10015** is scene **5965**, story **170**, saved
and player life **2**, player position **(1055, 512, 2243)** and mask
**96**, with all three presence bits. Combat task 138 has **177 HP**
and is at **(543, 512, 2425)**. The `portcov-v2` replay matched
through this poll.

## Frontier follow-up — Player dependencies

The three frontier bonus examples require the linked-player equipment
initializer at 0823AA28. Its helper 0823A5EC installs
`Player_RollModifierBonus` (0813E324) for modifier kind 35,
`Player_GetTargetFlag7Bonus` (0813E35C) for kind 37, and
`Player_GetTargetFlag8Bonus` (0813E374) for kind 38. A native linked
player with those slot records and a contact that evaluates its cost
callbacks is needed.

`Player_AddEventFlags` (0813B3AC) has a direct caller in
`ScriptActor_SetActionFlagsFromScript` (0815A8A0), which requires a
player and keyword `f`. The caller has no direct incoming branch in
the matching listing, and neither pointer form appears in the ROM.
The same scan found the wavering and spiral motion callbacks in table
08610CA8. Its reader `Player_UpdateInteractionCallbacks` (0815849C)
has neither a direct incoming branch nor a stored pointer in the scan.
These paths need a dispatch route before an ordinary recipe can select
them.

## Frontier follow-up — Bronze Armor facing action

[Ordinary controller movie](../tools/portcov/recipes/reachability-bronze-armor-facing-action.json).
Continue checkpoint 0004. Advance the Solar Station introduction in
scene 2799 and walk north into scene 2803 before story advances to 24.
Procedure 2806 calls 1628 to spawn Bronze Armor (variant 0). Approach
along its axis and use repeated B strikes until its guard breaks. Stay
on that axis through its counterattack so that its variant-0 decision
selects behavior 22.

`Armor_UpdateFacingAction29` (0818561C) first entered in the port at
poll **4547** and appears in the independent ROM execution map. At
closing poll **4608** both engines agree on scene **2803**, story
**23**, player position **(1408, 256, 2705)**, saved and player life
**88**, keys **0**, and all three presence bits. Task 94 remains at
**224 HP** after starting at **360**, and has advanced toward the
player from **(1408, 256, 2420)** at entry to **(1408, 256, 2745)**.

Armor's paired projectile callbacks (081857E0 and 0818573C) require
behavior 7. The variant-11 decision selects it when the player moves
farther away after its close alignment. Bank 0022 reached scene 3574
through 3724, 3718, and the upper pocket of 3569, but the route to the
Black Knight lead at CD24 stopped at the separate eastern platform.
The remaining scripted attack callback (08185858) uses behavior 9
from variant 7 or 9. The ordinary Flame Armor checkpoint supplies
variant 6 on an even lap. These leads remain open.

## Frontier follow-up — Hresvelgr collider contact

[Ordinary controller movie](../tools/portcov/recipes/reachability-hresvelgr-collider-contact.json).
Continue checkpoint 0022, enter scene 3583 from 3569, and advance the
story dialogue to the native battle in scene 3588. Approach Hresvelgr
and strike with B as it moves within reach. The port entered
`Collider_IgnoreCallback` (0819C024) at poll **6191**. The independent
ROM execution map contains the same original body.

At poll **6191** Hresvelgr has **1,019 HP** and the player has **220**.
Both engines match through poll **6313** in scene **3588**, story
**82**, with player position **(2591, 512, 2393)**, saved and player
life **215**, keys **96**, and all three presence bits. Combat task
147 has **1,011 HP** at **(2319, 831, 2485)**.

## Frontier follow-up — Vanargand part contact

[Ordinary controller movie](../tools/portcov/recipes/reachability-vanargand-part-contact.json).
Continue checkpoint 0070, which starts the variant-1 encounter in
scene 6165 at entrance 47. Approach the registered damage part
and strike it with B. The original `Vanargand_OnPartContact`
body (081A6EF8) entered in the port at poll **1731** and appears
in the independent ROM execution map.

The next poll drops combat task 50 from **8,004** to **7,832 HP**.
The `portcov-v3` replay matches through poll **1790** in scene
**6165**, story **187**, player position **(1091, 256, 943)**, saved
and player life **384**, keys **64**, and all three presence bits.
Vanargand remains at **7,832 HP** at **(640, 768, 640)**. The damage
part is installed by variant 1. The dream checkpoint 0001 starts
variant 0, whose initializer only sets the part's position.

### Vanargand Dark Trance grab

[Ordinary controller movie](../tools/portcov/recipes/reachability-vanargand-dark-grab.json).
Use the same initial strike and cycle to Dark Trance with Select+L,
then activate it with L. Wait for normal movement control before
approaching and pressing B. `Player_UpdateGrabMotion` enters at poll
**1923** and `Vanargand_OnPartTrigger` (081A6EBC) at **1932**. Both
original bodies appear in the ROM map. The port observes an initial
target notification with message 0 and amount 0.

Both projections match through poll **2048** in scene **6165**,
story **187**, player position **(1055, 256, 863)**, both life values
**384**, keys **0**, and all three presence bits. Task 50 is at
**(768, 512, 768)** with **7,832 HP**. Its HP holds through the grab
interval after the earlier ordinary hit.

## Frontier follow-up — Axe route prerequisite

Ordinary checkpoint 0030 reaches scene 3998 from 4006 via 3960,
3967, 3972 and 3992. Its Axe defeat flag `r708[0x148.5]` is already
set, so the encounter does not spawn. The earlier `b40` recording
reaches 3972 with that flag clear on story 99. Its terrain at that
point lacks the crossing to CD24, including the bridge cells in rows
4 and 5 present in the later 0030 route. The remaining lead is to
reach the crossing with the encounter's defeat flag clear.

## Frontier follow-up — Carmilla's Paradise scene

[Ordinary controller movie](../tools/portcov/recipes/reachability-carmilla-paradise-scene.json).
Continue 0069 and approach Carmilla from the lower platform in scene
6138. Crossing trap CCBB calls 6071 and starts director table 128.
Advance the text with A to run Carmilla's commands 26, 27 and 30.
The three corresponding bodies appear in the original execution map.

| Port first poll | Function |
|---:|---|
| 2304 | `SceneCharacter_StartTimedState14` (081CC700) |
| 2821 | `SceneCharacter_WaitForTimedState15` (081CC72C) |
| 3041 | `SceneCharacter_WaitForTimedState16` (081CC760) |

The `portcov-v3` comparison matches through poll **4804** with story
advanced from **184** to **185** in scene **6138**. Saved and player
life are **460**, player position is **(2955, 1792, 2428)**, the keys
are **0**, and all three presence bits are set. Carmilla (scene actor
ID 9459) is at **(2944, 1792, 2176)**.

## Frontier follow-up — Trinity at the Piledriver

[Ordinary controller movie](../tools/portcov/recipes/reachability-trinity-piledriver.json).
Continue checkpoint 0026 in scene 6211. Advance Trinity's dialogue,
approach the north exit around the center of the arena, and cross
trigger CD22. GCL procedure 3342 starts scene-message director 38.
Advance the text to reach Trinity's command 76, which selects command
slot 61 and calls `StoryCharacter_UpdateAnimation15State` (081C785C).
The port first enters it at poll **6273** and the ROM executes the
original body within the agreed interval.

The `portcov-v3` replay matches through poll **7753**, closes at story
**87** in scene **6231**, and has player position **(1920, 512, 1920)**
with **200** life, zero keys and all three presence bits set. The
same command appears in director 36. The other native lead is director
81 in room 4704 below story 136, where Trinity receives commands 85
and 86. The tested approach from 0043 reached CD23 in room 4787
without a transition. The director scan found no kind-5 entry with
Trinity's command 74.

## Frontier follow-up — Tutorial Otenko in Solar Sensor and Time

[Ordinary controller movie](../tools/portcov/recipes/reachability-otenko-sensor-time.json).
Boot checkpoint 0086 to the title screen. Open Options, move to the
tutorial row, move five positions right to Solar Sensor and Time, and
play it through to the return to Options. Procedure 1480 begins the
options tutorial, and procedure 1482 creates its Otenko controller
during the applicable chapters in scene 1480.

| Port first poll | Function |
|---:|---|
| 1599 | `TutorialOtenko_UpdateLargeRestAnimation` (081E6604) |
| 1600 | `TutorialOtenko_UpdateRotatingAnimation7` (081E8EA8) |
| 1935 | `TutorialOtenko_MoveAlongScriptedCurve` (081E6E0C) |
| 2380 | `TutorialOtenko_UpdateRotatingAnimation6` (081E8C84) |

The ROM executes all four original bodies. The `portcov-v3` replay
matches through poll **3913** with zero keys, story **1**, saved life
**990**, and presence **3** for the game state and variable bank.
The player slot is absent on both sides. A separate rendered replay
of the same closing input shows Options with Solar Sensor and Time
selected, and all 240 × 160 RGB pixels match.

The four palette examples in the frontier use animation phases 11 and
12. Their registry command keys are 7F67 for forward fade and 7F44 for
reverse fade. The script registry index found no procedures issuing
either command, and the nine tested Options tutorial choices did not
call the palette callbacks during the sampled playback.

## Frontier follow-up — Otenko's epilogue animation

[Ordinary controller movie](../tools/portcov/recipes/reachability-otenko-epilogue.json).
Continue the Best Ending checkpoint 0085 in scene 6612 and advance
the text with A. The entrance starts director 145. At step 40 Otenko
receives command 18, selects state 0x18, and reaches
`Otenko_UpdateAnimation21` (081CEB58). The port first enters the
callback at poll **5005**, with scene actor 40190 at
**(1529, 1024, 2859)**. The ROM execution map includes its original body.

The `portcov-v3` replay matches through poll **5292** in scene **6616**
after story advances from **192** to **193**. At closing the saved life
is **460**, input is A, and presence **3** reflects the absent player
slot. Director tables 107 and 144 also send command 18 to Otenko.

## Frontier follow-up — Nidhoggr's grid duel

[Ordinary controller movie](../tools/portcov/recipes/reachability-nidhoggr-duel-contact.json).
Continue checkpoint 0046 in the grid arena, scene 4915. Confirm the
prompts with A through a first defeat and retry. Approach Nidhoggr
along the central lane and attack with the sword. The port first
calls `NidhoggrDuel_RemoveSprite` (080297E8) during the reset at poll
**3982** and `NidhoggrDuel_OnDamageCollision` (08029870) at poll
**4127**. The ROM executes both original bodies. The new duel actor,
task 124, loses **127 HP** from poll 4127 to 4128.

The `portcov-v3` replay matches through poll **4781** with the duel
actor at **817 HP** and the player at **146 HP**, scene **4915**,
story **144**, position **(2961, 256, 2875)**, zero keys and all three
presence bits set. The body collider and separately registered
damage-reaction callback remain open.

## Frontier follow-up — Weapon Shop equipment transactions

[Ordinary controller movie](../tools/portcov/recipes/reachability-weapon-shop-transactions.json).
Continue 0017, open the San Miguel map, and tap L four times to
select the Weapon Shop. From the floor in scene 1928, approach the
counter and choose Buy. Purchase two copies of the first catalog
sword, sell the first copy, swap inventory slots 0 and 1 in the
reposition mode, and discard the remaining spare copy. Back out to
the shop floor.

| Port first poll | Function |
|---:|---|
| 2268 | `Shop_BeginEquipmentCatalogMove` (080607B0) |
| 2593 | `Shop_BeginEquipmentSpecialMove` (08060660) |
| 2741 | `Shop_BeginEquipmentSwapPair` (0806055C) |
| 2961 | `Shop_BeginEquipmentRemoveMove` (08060708) |

The ROM executes all four original bodies. The `portcov-v3` replay
agrees through poll **3117** in scene **1928**, story **64**, at player
position **(896, 256, 1152)**, with **49** life, zero keys and all
three presence bits set.

A separate read-only input-poll comparison of all 16 equipment
records and the currency field agrees at every poll from 1700
through 3117. The ROM harness regions are `02000710+1c0:100`
and `02000710+7b0:2` in hexadecimal. The port reads the same fields
at entry to `Input_UpdatePadStates`.

| First poll with outcome | Equipment kinds in slots 0–4 | Currency |
|---:|---|---:|
| 1700 | 0, 1, 2, empty, empty | 5,974 |
| 2280 | 0, 1, 2, 0, empty | 5,874 |
| 2344 | 0, 1, 2, 0, 0 | 5,774 |
| 2605 | 0, 1, 2, empty, 0 | 5,854 |
| 2753 | 1, 0, 2, empty, 0 | 5,854 |
| 2973 | 1, 0, 2, empty, empty | 5,854 |

## Frontier follow-up — Vanargand head departure

[Ordinary controller movie](../tools/portcov/recipes/reachability-vanargand-head-departure.json).
Continue checkpoint 0072 at Worst Ending Part 3 and advance the
dialogue with A. The port first enters `SceneMover_InterpolateScreenX`
(081EEE34) at poll **1990** in scene 6323. In scene 6587 it enters
`VanargandHead_UpdateShakingDeparture` (081EEECC) at poll **6670**.
The original ROM bodies both execute in the agreed interval.

The `portcov-v3` replay agrees through poll **7978**, where both
engines have reached scene **6587**, story **191**, with **460** player
life, player position **(1911, 256, 1447)**, zero keys and all three
presence bits. The departing head task 83 is gone. The linked
combat projection then contains head task 141 at **2,000 HP**.
Checkpoints 0076 and 0084 reached both departure callbacks on the port
as well. The no-op callbacks at 081EEE30 and 081EEEBC were absent from
the tested original traces.

## Frontier follow-up — Player diagonal standing cue

The [Best Ending epilogue movie](../tools/portcov/recipes/reachability-otenko-epilogue.json)
also witnesses `PlayerCue_UpdateStandDiagonal` (0814FC24) at poll
**4686**. Director 145 step 36 sends player command 39. The ROM executes
the original body in the same agreed interval that closes at story 193.
Directors 48, 57, 58, 107 and 147 also send command 39. Player command
16, 25 and 26, which can select the recoil or aim updates, did not
appear in the director table scan.

## Frontier follow-up — Dash at two sensor levels

Both movies start from checkpoint 0070 and select the ordinary Dash
with L. Both engines execute `Player_CanSpendSharedResource`
(0813F8B4) and `Player_UpdateResourceDash` (08141FA0).

- [Rejected Dash](../tools/portcov/recipes/reachability-player-resource-dash-rejected.json)
  continues at the stored calibration and sensor value 232. The two
  functions enter at port poll **1690**. With solar level **0**, the
  action selects mode **2**, phase **1**, and returns to idle at
  **1697**. The strict replay closes at poll **1713** at
  **(1280, 256, 1280)**, the starting position.
- [Bright-light Dash](../tools/portcov/recipes/reachability-player-resource-dash-bright.json)
  opens Solar Sensor Setting from title Options and captures baseline
  **231** through the native menu. After selecting Continue, the
  sensor input changes from **232** to **64** at video frame **2333**.
  Both functions enter at port poll **2466**. With solar level **10**,
  the action selects mode **2**, phase **0**, speed **32**, and duration
  **16**. The Dash advances both horizontal coordinates from **1296**
  to **1626**, returns to idle at **2481**, and closes at poll **2492**
  at **(1626, 256, 1626)**.

Both closing polls have scene **6165**, story **187**, **460** life,
zero keys, all three presence bits and Vanargand at **8,004 HP**.
A supplemental read-only comparison agrees at every poll from
1680 and 2450 respectively through closing, using regions
`02000580+457:2,02000580+4f0:2,02000710+876:2` in the ROM harness
and the same offsets at `Input_UpdatePadStates` on the port.

## Frontier follow-up — Live Solarsmith result

[Ordinary controller movie](../tools/portcov/recipes/reachability-solarsmith-forge-result.json).
Continue checkpoint 0017 to the Solarsmith workshop. Open and dismiss
the notice, then approach the smith from the west and choose Forge.
Select the first sword, Gradius, and the first accessory, Leather
Armor, and confirm. Procedure 2123 opens the native result game in
scene 2128. Advance the minigame and result dialogue with A until
returning to the workshop.

The port first enters `ResultMenu_ConfigureLayers` (0801B49C),
`ResultMenu_SetPhase` (0801B534), and `ResultMenu_IsPhaseStart`
(0801B54C) at poll **2998**, and `Transformation_Charge` (0801BA0C)
at **6911**. All four original bodies execute on the ROM in the
agreed interval.

The `portcov-v3` replay agrees through poll **7533** in scene
**2126**, story **64**, position **(1152, 256, 1280)**, life **49**,
zero keys and all three presence bits. Both engines consume
accessory slot 0, kind 11, and update the Gradius record at
poll **7012**. Both report 16 misses and 143 condition and increment
the forge count from **0** to **1** at poll **7269**. The supplemental
raw comparison agrees from poll 1700 through closing for the regions
`02000710+160:20,02000710+1c0:10,02000710+664:2,02000708+2ac:c`
at the input boundary.

## Frontier follow-up — Count threshold transition

[Ordinary controller movie](../tools/portcov/recipes/reachability-count-threshold-transition.json).
Continue checkpoint 0026, pass the Piledriver scene and enter scene
6231 as in the Trinity movie. Stay near the Count until incoming
attacks bring the player to **39 HP** and the scripted sequence
starts. The port first enters `SceneActorState_AdvanceToState02`
(0802367C) at poll **8999**. The original ROM body also executes in
the agreed interval.

The `portcov-v3` replay matches through poll **9208** in scene
**6231**, after story advances from **87** to **88**. The player is
at **(2000, 512, 2000)** with **39** life, zero keys and all three
presence bits. The combat Count task 96 has been replaced by the
scripted Count task 144, at **(2000, 512, 1600)** with **1,000 HP**.
The scene's opening dialogue was visible by the closing input.
The grab particle callback still needs the Count to hold the player
through the health-drain animation frame.

## Frontier follow-up — Monster Book chain, wobble, and blink

[Ordinary controller movie](../tools/portcov/recipes/reachability-monster-book-chain-wobble-blink.json).
Continue checkpoint 0066 and enter the Monster Book from the library
counter. Use the shoulder buttons to change categories and open
already-unlocked, zero-based entries **13**, **65**, and **71** in
order. Close each detail page with B, then return to the library floor.

| Display entry | Port first poll | Function |
|---:|---:|---|
| 13 | 2082 | `PaletteTransition_InitializeChainDisplays` (081D3B58) |
| 13 | 2082 | `sub_081D3C90`, the chain update (081D3C90) |
| 65 | 2419 | `PaletteTransition_UpdateWobble` (081D39E0) |
| 71 | 2724 | `PaletteTransition_UpdateBlink` (081D3A98) |

The ROM executes all four original bodies. The `portcov-v3`
comparison agrees through poll **3122** at the library floor in
scene **2293**, story **175**, position **(640, 256, 2176)**,
life **440**, zero keys and all three presence bits. Rendered
samples from both engines match at every pixel for the three
detail pages and the return to the floor. These snapshots were
taken after video frames 2179, 2549, 2859, and 3137.

## Frontier follow-up — Warehouse sword deposit

[Ordinary controller movie](../tools/portcov/recipes/reachability-storage-sword-deposit.json).
Continue checkpoint 0017, open the San Miguel map, and tap L twice
after the map opens to select the coffin shop. Approach Violet on
the north side and select Warehouse. Open the sword category,
move the third sword to the first warehouse slot, and confirm
the sort prompt before leaving the menu.

| Port first poll | Function |
|---:|---|
| 2476 | `Storage_FindEquippedItemSlot` (081BDA10) |
| 2600 | `MenuPanel_IsEntryAvailable` (081BDA44) |
| 2600 | `MenuPanel_IsEntryEmpty` (081BDAA8) |
| 2727 | `MenuPanel_ShowDescription` (081BDC34) |

The ROM executes all four original bodies. Both engines move
equipment kind **2** from slot **2** to slot **16** at poll
**2612**, as verified by a read-only comparison of all 32
equipment records from poll 1700 to closing
(`02000710+1c0:200` at the input boundary).

The `portcov-v3` replay agrees through poll **3111** on the
coffin shop floor, scene **2537**, story **64**, player position
**(1664, 256, 768)**, life **49**, zero keys, and all three
presence bits.

## Frontier follow-up — Dark Castle purification orb

[Ordinary controller movie](../tools/portcov/recipes/reachability-dark-castle-purification-orb.json).
Start checkpoint 0065, calibrate the sensor in title Options, then
Continue and set the sensor input to 64 at video frame 2633. Defeat
Ratatosk using sword strikes and healing items selected through the
pause menu. Advancing the dialogue returns to scene 5952. Confirm
that the sun is out to enter the Pile Driver in scene 6195. This
Dark Castle route configures resource index **4**.

The port first enters the entry-task creator at poll **11041** and
then enters
`LinkEffect_UpdateEndpoints` (0819A698) and
`LinkEffect_UpdateSecondOrb` (0819A954) at poll **11684**.
The ROM trace includes all three original bodies. The paired movie
finishes at poll **12871** in scene **6195**,
story **172**, at **(1680, 256, 3732)** with **321** player life,
zero keys and all three presence bits. The panel remains in effect
state **10** with **1,888** resource and solar level **10**. The
same read-only poll comparison observes the resource of **4,000**
at creation and **2,514** at the orb callback. Its regions are
`02000710+618:4,02000710+876:2,020004a4+4fc:2,020004a4+133a:1`,
sampled from poll 11040 through the closing poll. The periodic
request's code takes an idle emitter directly from state 0 to 3.
The linked-entry and projectile-burst examples still need a native
transition to state 1.

## Frontier follow-up — Dark Generator RTC write

The [controller recording](evidence/reachability-dark-generator-overdue-loan.json)
starts from checkpoint 0000 on the checkpoint's saved bank date, August 6,
2007. Use the Dark Card in Valuables, choose Dark Loans, and borrow the
maximum. Exit to San Miguel, buy ten 100-Soll swords, and go to the clock
shop. After talking to Ennio, move the date forward four days in the date
menu and press Start. Checkpoint 0032 also permits the loan. Its nearly full
energy bar allows only a small balance, so 0000 supplies the complete route.

The date change collects all the available funds and leaves **106** Soll
unpaid at poll **8231**. Exit the clock shop, select Sealed Prison on the
World Map, and explore the dungeon. Its arrival event runs before the debt
check. Walk through CD23 from scene 2823 into scene 2814, where the overdue
check dispatches GCL 1001 and then 1003. Advance the dialogue and tap Left
at the work prompt. After paying the debt, advance the closing dialogue.

The port first enters `DarkGenerator_BeginInteraction` (081C1E00) at poll
**13801**, then `DarkGenerator_ClearPlayerInputHistory` (081C17EC),
`DarkGenerator_ResetPlayerForInteractionPrompt` (081C1820),
`DarkGenerator_UpdateGaugeIndicator` (081C1918), and
`DarkGenerator_ShowValueDisplay` (081C1A58) at poll **14042**.
The ordinary verifier rejects the movie at poll **12312**, when the port
enters the debt sequence and the original ROM resumes dungeon play. The
read-only debt status first disagrees at poll **8359**. It returns from 64
to 2 on the ROM after reading the cartridge clock, while the port retains
the advanced date. The local mGBA `src/gba/cart/gpio.c` ignores the payload
for RTC date and time writes in `_rtcProcessByte`.

For diagnosis, use the original verifier-generated ROM harness script and
insert `rtc 1186747200` immediately after the final `holdt START 2`, after
**8216** pad polls. This mirrors the in-game date write. With the inserted
command, all **15,593** projected input samples are byte-identical and the
ROM trace includes the named original bodies. Both engines observe debt
**1,449 → 106 → 0**, multiplier **5**, and return to scene **2814** at
story **64**, position **(896, 390, 634)**, life **160** and zero keys.
These read-only regions agree from poll 1680 through 15592:
`02000710+50c:4,02000710+7b0:2,02000710+77c:4,02000710+534:2,02000708+99:1,02000260+590:2,02000260+59c:4,02000580+522:2`.
The work-limit callback 081C1DCC needs a longer shift. The recording stays
outside the replay ledger until its RTC policy supports cartridge date writes.

## Frontier follow-up — Octopus capture and evasion

Continue checkpoint 0044 in the Third Ship helm room, scene **4855**,
story **139**. Three Octopus actors are already present, each with
**266 HP**. Walk west from the door and then toward the southern
Octopus. The two movies share this approach and both enter
`Octopus_UpdateCaptureAttack` (080E9C20) at port poll **1980**.

- [Capture and escape](../tools/portcov/recipes/reachability-octopus-capture.json)
  stays in reach. `Octopus_UpdateHold` (080EA064) first runs at port poll
  **2018**. Both engines observe the first 7 HP loss at poll **2019**
  and repeated 7 HP losses eight polls apart through poll **2195**.
  The port enters the throw and release bodies (080EA410, 080EA65C) at
  polls **2200** and **2209**. Recover and retreat across the approach.
  Both engines match through poll **2717** with player life **127**,
  position **(3268, 512, 2921)**, zero keys and all three presence bits.
- [Evade the windup](../tools/portcov/recipes/reachability-octopus-evade.json)
  moves away as the Octopus starts the capture animation.
  `SceneActorReaction_PlayEntry17` (080E9F88) first runs at port poll
  **2021** as the attack ends. No capture or damage occurs. Both engines
  match through poll **2404** with player life **320**, position
  **(3202, 512, 3041)**, zero keys and all three presence bits.

The two original ROM traces contain the corresponding original bodies.
All three Octopus actors retain **266 HP** at both closing observations.
`Octopus_OnAttackContact` (080E98B0) is still open. Its initializer
registers an attack collider with zero bounds, and the observed hold
begins through the separate adjacent-target check.

## Frontier follow-up — Screamer defeat and particle-pool teardown

[Ordinary controller movie](../tools/portcov/recipes/reachability-screamer-defeat.json).
Continue checkpoint 0042 in scene 4729. Exit through CD27, then CD22
in 4771, then CD24 in 4767. Scene 4776 holds three live Screamers.
Switch to the Gun Del Sol with Select and R, approach the first
Screamer at **(496, 632, 1408)**, and fire toward the wall from
**(784, 512, 1406)**. Four shots deal **58** damage each. The port
emits particles at poll **3188** and destroys the pool at poll **3397**
when the player returns through CD22. The original ROM trace executes
all rank-42 enemy-attack particle pool bodies, including its lifetime
callback, release, update, and teardown.

The `portcov-v3` projection agrees through poll **3574** in scene
**4767**, story **131**, at **(896, 512, 1926)** with player life **280**,
zero keys and all three presence bits. A separate read-only sample of
Screamer position, defeat state, HP, pool mask, and singleton pointer
agrees at every poll from **2560** through closing. The Screamer goes
from **190 HP** to **132**, **74**, **16**, and finally **−42** with its
defeat flag set. The active pool mask changes from 127 to 38 to 0.
The singleton is cleared on room exit. The sampled memory regions are
`0200e614:6,0200e7b4:6,02000604+18:4,02000604:4`.

## Frontier follow-up — Ancient Tree Warp Circle

[Ordinary controller movie](../tools/portcov/recipes/reachability-warp-circle-ancient-tree.json).
Continue checkpoint 0024 in scene 3472. Walk north from the doorway,
turn west to climb the ramp, and approach the Warp Circle at
**(2176, 512, 1920)**. Press A at full lift. The port enters the player
interaction at poll **2243**, the tether proximity test at **2254**,
and script-particle emission at **2310**. The original ROM trace
contains those bodies, the extension at 08052CE4, and the particle
wait at 08052D34.

The warp takes the player to scene **3363**. The port enters the
retraction wait at poll **2487** and the interaction finish at **2503**.
The original ROM also executes both bodies. The replay matches through
poll **2524** with story **84**, player life **220**, position
**(1408, 1024, 3200)**, zero keys and all three presence bits.

## Frontier follow-up — Sabata's alternate projectile

[Ordinary controller movie](../tools/portcov/recipes/reachability-sabata-projectile-alternate.json).
Continue 0033 in the live Sabata fight. Approach along the center, then
move through the west and east approaches as Sabata pursues the player.
The port first enters `Sabata_UpdatePursuitSpin` (0817DA1C) at poll
**3027**, `ActorEffect_SpawnAtAngle` (0817ACD0) at **3048**,
`Sabata_UpdateRepeatedShot` (0817D7AC) at **3406**, and the projectile
setup `ActorEffect_InitializeOffset` (0817D67C) at **3422**.

The projectile manager selects type 1. The port first enters
`ProjectileTask_StartAlternateTimedAnimation` (081D85BC) at poll
**3437** and `ProjectileTask_OnAlternateTimedAnimation` (081D85DC) at
**3438**. The original ROM trace contains all six original bodies.
Both engines observe life **141** at poll **3453** after the first
projectile and agree through poll **3648** in scene **4233**, story
**113**, at **(3499, 256, 2511)** with player life **102**, zero keys
and all three presence bits. Sabata remains at **1,612 HP**.

## Frontier follow-up — Coffin Bike Spread

[Ordinary controller movie](../tools/portcov/recipes/reachability-coffin-bike-spread.json).
Continue stock checkpoint 0037 and open the garage from San Miguel.
Talk to the Coach, choose Custom, and equip Spread in the special
slot. Return to the world map through the town exit, select Pirate
Island, and press A during the Coffin Bike approach. The special
slot changes from **0** (Repair) to **3** (Spread) at poll **2725**.

The port enters `ActorAction_TrySpawn` (0811F7EC), the following
effect initializer (0813A24C), and the following state (08139FE0) at
poll **4150**. The first activation occupies slot 0 for 300 ticks
and hides it at **4450**. The second activation reuses slot 0 at
**4940**, reaches the animation completion callback (0813A418)
at **4961**, and hides the slot at **5240**. The original ROM trace
contains the same bodies, including 08139FB8 for expiry.

The `portcov-v3` projection agrees through poll **5483** in scene
**6288**, story **117**, with saved player life **280**, no on-foot
player actor, zero keys, and scene and game-state presence. A separate
read-only sample agrees at each poll from **2600** through closing
for the equipped special, pool pointer, slot state, sprite hide bit,
position, and duration. The sampled memory regions are
`02000710+7a6:2,020004d4:4,020004d4+18:4,020004d4+78:4,020004d4+bc:c,020004d4+e4:6,020004d4+1c0:6`.

## Frontier follow-up — Accessory Shop and Item Shop transactions

Both controller movies start from stock checkpoint 0017 and use the San
Miguel map. The different counters select the accessory and item branches
of the shared transaction controller. Together with the Weapon Shop and
Accessory Shop move movies, they enter every callback listed in rank 51.

- At the Accessory Shop, buy catalog slot 0, sell it from bag slot 7,
  discard the original accessory in slot 0, and sort the bag. The
  accessory confirmation body 08062040 first runs at poll **2152**.
  Both engines record a type-0 accessory in slot 7 and **5,874** currency
  at **2236**, then clear the slot and restore currency to **5,924** at
  **2430**. The discard clears slot 0 at **2771**. The sort writes
  **[1, 12, 12, 12, 28, 28]** into slots 0 through 5 at **2973**.
  Both engines close in scene **2052** at poll **3237**.
  [Accessory Shop controller movie](../tools/portcov/recipes/reachability-accessory-shop-transactions.json)
- At the Item Shop, sell the first item in the full bag, then buy the
  second stock item into the empty slot. The item confirmation body
  08061FAC first runs at poll **2226**. Both engines record slot 0
  changing from item **1** to empty at **2288**, then to item **13**
  at **2530**. Currency changes from **5,974** to **5,999** and then
  **5,899**. Both engines close in scene **1995** at poll **2823**.
  [Item Shop controller movie](../tools/portcov/recipes/reachability-item-shop-transactions.json)

The `portcov-v3` projection agrees through both closing polls with
story **64**, player life **49**, position **(896, 256, 1152)**, zero
keys, and all three presence bits. The original ROM maps confirm the
named confirmation and transition bodies. Supplemental observations
also agree from poll **1700** through the end for all sixteen slots
and currency. The accessory samples read `02000710+160:20`, the item
samples read `02000710+a0:20`, and both read `02000710+7b0:2`.

## Frontier follow-up — Vanargand Head sprite trail

[Ordinary controller movie](../tools/portcov/recipes/reachability-vanargand-head-sprite-trail.json).
Continue bike checkpoint 0071 and advance the dialogue with A until
Vanargand Head takes its periodic attack state. The port first enters
the periodic sequence (081EE130) at poll **7075** and the offset
emitter (081ECBC0) at **7135**. At **7135**, the first motion trail
occupies slot 0. The impact callback (081F2534) runs at **7181**,
the trail releases at **7182**, and the separate impact sprite
destructor (081F2BFC) runs at **7205**. Both engines execute all
rank-55 trail bodies.

The `portcov-v3` replay agrees through poll **7403** in scene
**6322**, story **189**, with Vanargand Head at **1,000 HP**,
saved player life **460**, no on-foot player actor, and zero keys.
Read-only samples of head health, trail occupancy, state, fixed-point
position, and age agree at each poll from **7050** through closing.
The first trail releases slot 0 before the second spawns at **7195**,
and all four completed trails free the same slot. A fifth trail is
active at closing. The sampled memory regions are
`0200ccf8:2,0200d2bc:4,0200d2c4:10,0200d348:4`.

## Frontier follow-up — Sabata health thresholds and summon

[Ordinary controller movie](../tools/portcov/recipes/reachability-sabata-summon-sequence.json).
Continue stock checkpoint 0033 and quick-change to the gun. Align at
range, fire during Sabata's vulnerable windows, and restore life and
energy through the ordinary Pause Menu. The first clean shot reduces
Sabata from **1,612** to **1,481 HP** at poll **2137**. Both engines
observe **805 HP** at **6858**, then **402 HP** at **9603**.

The port enters the timed effect (0817DF74) at poll **8800**,
the state-15 and state-16 transitions (0817B504 and 0817B554)
at **9977** and **10289**, the summon spin (0817EBB4) at **10309**,
and the bobbing formation (0817AD7C) at **10319**. The original ROM
trace confirms these bodies, the native advance-step dispatcher
(081803D8), and the subtype dispatcher and its idle effect
(0817B5A4 and 0817B3EC) before closing.

The `portcov-v3` projection agrees through poll **10478** in scene
**4233**, story **113**, at **(2716, 256, 1921)** with player life
**115**, zero keys, all three presence bits, and Sabata at **402 HP**.

## Frontier follow-up — Coffin Bike Mine

[Ordinary controller movie](../tools/portcov/recipes/reachability-coffin-bike-mine.json).
Continue from 0037, select Mine in the coach's customization menu,
and enter the Pirate Island approach. The saved special changes
from **0** to **1** at poll **2725**. A at **4150** enters the
alternate projectile callback (0811F75C), creates the six-slot
manager, and starts the fall. The first mine starts its 300-tick
active state at **4170**. A second mine occupies slot 1 while
slot 0 is active at **4375**, when the original executable also
runs the same-kind slot scan (08139CC0). The first mine hides and
emits its scatter burst at **4470**.

The `portcov-v3` replay agrees through poll **5483** in scene
**6288**, story **117**, with saved player life **280**, no on-foot
player actor, and zero keys. Both sampled slots are inactive after
**5482**. Supplemental observations of the special, pool pointer,
slot activity, handler, sprite hide bit, position and duration
agree at each poll from **2600** through closing. The sampled regions
are `02000710+7a6:2,020004d0:4,020004d0+18:4,020004d0+78:4,020004d0+b8:c,020004d0+e0:6,020004d0+1b8:6`.

## Frontier follow-up — Coffin Bike Sidewinder and Fairy Tail

Both controller movies use the regular B attack and enter the native
projectile profile creator (08114928). The garage movie selects a
rotating profile. The final approach checkpoint already carries
the accelerating profile.

- Continue 0037, equip Sidewinder in the garage, then enter the Pirate
  Island approach. At poll **4243**, both engines start two rotating
  shots. Each enters the directional sprite initializer (0811473C)
  and rotating flight (08113BBC). Both slots release at **4313** after
  their first lifetime. The replay matches through **4898** in scene
  **6288** at story **117**, with saved player life **280**.
  [Sidewinder controller movie](../tools/portcov/recipes/reachability-coffin-bike-sidewinder.json)
- Continue 0071 with Fairy Tail equipped. Advance the dialogue and fire
  in the live approach to Vanargand Head. At **6976**, both effects enter
  the unsequenced sprite initializer (081147BC) and accelerating trail
  (08113920). The first collision enters 0811454C and removes one slot
  with a burst at **6991**. The other slot expires at **7056**. The
  replay matches through **7525** in scene **6322** at story **189**,
  with Vanargand Head at **1,000 HP** and saved player life **460**.
  [Fairy Tail controller movie](../tools/portcov/recipes/reachability-coffin-bike-fairy-tail.json)

The original ROM maps confirm the named bodies. Read-only observations
of the selected weapon, pool pointer, both slots' handlers, occupancy and
lifetimes, and the first slot's position also agree from poll **4200**
for Sidewinder and **6950** for Fairy Tail through their closing polls.
The sampled regions are
`02000710+7a0:2,020004c8:4,020004c8+18:4,020004c8+b8:c,020004c8+e0:8,020004c8+f0:4,020004c8+1b8:8`.

## Frontier follow-up — Pause Menu accessory transactions

[Ordinary controller movie](../tools/portcov/recipes/reachability-pause-accessory-transactions.json).
Continue 0070, open the Accessory page, and select Move. Cancel the
first destination selection to exercise cursor restoration (08170EE8
at poll **2295**). Confirm the second attempt. Accessory slots 0 and 1
exchange **9** and **25** at **2409**. Sort at **2614**, then discard
accessory **1** from slot 1 at **2938**. Both engines observe the same
slot mutations and enter all thirteen rank-69 bodies before closing.

The `portcov-v3` replay matches through poll **3244** back in scene
**6165** at story **187**, position **(1775, 256, 1280)**, player
life **384**, zero keys, and all three presence bits. Vanargand remains
at **8,004 HP**. A separate sample matches all sixteen accessory slots
and currency at each poll from **1700** through closing. The sample
reads `02000710+160:20,02000710+7b0:2`.

## Frontier follow-up — Coffin return after a floor trap

[Ordinary controller movie](../tools/portcov/recipes/reachability-coffin-trap-bounce.json).
Continue 0015 with the live coffin. Clear both Mummies in 3112, then
return to 3107 for the coffin. Pull it forward through 3112, 3124,
3141, 3148 and 3154. Release and regain the grip after the coffin
struggles in the longer rooms. In scene 3161 pull it toward the
floor trap at **(1152, 512, 896)**.

The trap sends the player back to scene **3154**. The coffin
disappears during transition at poll **9364** and returns at **9368**
in state 8 at **(1152, 256, 896)** with display height offset
**1,470**. Both engines enter the bounce update (0804CB4C) and
ring emitter (08048BA8). The ring is emitted at **9418**. The
coffin returns to state 0 at **9446** with the charge flag set.

The `portcov-v3` replay agrees through poll **9595** at story
**58**, player life **85**, player position **(1152, 256, 896)**,
zero keys, and all three presence bits. The coffin's kind, position,
state, animation offset and charge also agree at every poll from
**9220** through closing. The raw samples read
`02000488:4,02000488+1a:1,02000488+50:6,02000488+255:3,02000488+380:8,02000708+6e:1`.

## Frontier follow-up — Vorn hidden recovery

[Ordinary controller movie](../tools/portcov/recipes/reachability-vorn-hidden-recovery.json).
Continue checkpoint 0032 at the recorded midnight clock. Backtrack from
4217 through 4192, 4158 and 4136, then take exit CD23 into
4095. The scene's dark-phase condition enables the hidden-start Vorn
named `E04A`.

Both engines enter `Vorn_UpdateHiddenRecovery` (080AD1C0) at poll
**4099**, then `Vorn_RestoreSavedState` (080AD270) at **4127**. While it
restores, the actor temporarily has **1 HP** and control kind **13**.
At **4166**, `SceneActor_ResetContextAnimation` (080B1E60) runs, and
the actor returns to its initial control and **248 HP**. It resumes
movement with no player attack.

The strict movie agrees through poll **4287**, with scene **4095**,
story **110**, player life **231** and position **(634, 256, 1664)**,
and Vorn at **(1506, 256, 2133)** with **248 HP**. Position, HP, state,
control, callback, and reaction flags also agree from **4100** through
closing. The sample uses actor address `020106E4` and offsets `5C`,
`9C`, `21C`, `2A8`, `2B3`, `2CC`, and `6D4`.

## Frontier follow-up — Solarsmith Sol weapon modifier

[Ordinary controller movie](../tools/portcov/recipes/reachability-solarsmith-sol-modifier.json).
Continue checkpoint 0066 and open the Solarsmith workshop. In Forge,
select equipment slot 0, kind 3, and material slot 10, kind 7. Follow
the marker during the tracking phase and press A near the target during
the timing phase. Both engines report **159 precise marks**, zero close
marks, zero misses, and **1,000 condition**. The recipe consumes the
material and replaces the equipment with kind **7** and modifiers
**4** and **18**.

Dismiss the result dialogue, return to the World Map, and enter White
Forest through the challenge menu. The forge removes the transformed
sword from the equipped list. In scene **3865**, open Pause Menu page 4,
choose Equip, assign bag slot 0 again, and return to the field. The
first subsequent swing invokes `Player_OnWeaponHitApplySol` (0813E3D4)
at **9724** and sets the attack variant to **1**. The collider reaction
field is **1** from **9734** through closing. The swing takes place in
the entrance room with no target actor.

The strict replay agrees through poll **9814** at story **175**, with
player life **440**, position **(1664, 256, 2950)**, and zero keys.
Material, equipment, equipped slots, forge score, callback pointer,
action variant, motion, and reaction flags agree at each input poll
from **7000** through closing. The supplementary sample reads
`02000710+174:2,02000710+1c0:10,02000710+664:2,02000710+68:4,02000708+2b2:6,02000708+e4:8,02000580+c8c:4,02000580+ac9:1,02000580+457:1,02000580+bc4:4`.

## Frontier follow-up — Solarsmith Earth weapon modifier

[Ordinary controller movie](../tools/portcov/recipes/reachability-solarsmith-earth-modifier.json).
Continue checkpoint 0066 and forge equipment slot 4, kind 14, with
material slot 10, kind 7. The tracking and timing rounds produce
**159 precise marks** and **1,000 condition**. At poll **7148** the
material is consumed and equipment slot 4 becomes kind **21**, with
modifiers **8** and **21**.

Clear the result dialogue and use Pause Menu page 4 to equip the
resulting sword on the workshop floor. Equipment slot 4 is assigned
at **7977**, and the callback is installed at **8019**. The first swing
enters `Player_OnWeaponHitApplyEarth` (0813E414) at **8115**, sets attack
variant **6**, and places `0x20` in the collider reaction field at
**8125**.

Both engines agree through poll **8205** in scene **2126**, story
**175**, with player life **440**, position **(1152, 256, 1520)** and
zero keys. The supplementary comparison uses the Sol recipe fields
with the equipment region `02000710+200:10` for slot 4. All fields
agree from poll **7000** through closing.

## Frontier follow-up — Solarsmith Flame weapon modifier

[Ordinary controller movie](../tools/portcov/recipes/reachability-solarsmith-flame-modifier.json).
Continue checkpoint 0066 and forge equipment slot 2, kind 11, with
material slot 10, kind 7. Both engines record **159 precise marks** and
**1,000 condition**. At poll **7148** the forge consumes the material
and replaces the equipment with kind **14**, with modifiers **5** and
**20**.

Clear the result dialogue and assign the forged sword on Pause Menu
page 4. The equip operation adds slot 2 at **7993**, and the callback
is installed when the menu closes at **8035**. The first swing invokes
`Player_OnWeaponHitApplyFlame` (0813E3E4) at **8131** and sets variant
**3**. The attack collider reaction field becomes **4** at **8142**.

Both engines agree through poll **8221**, on the workshop floor in
scene **2126**, story **175**, player life **440** and position
**(1152, 256, 1520)**. The raw checks use the Sol recipe fields with
equipment region `02000710+1e0:10`. All these fields agree at every
input poll from **7000** through closing.

## Frontier follow-up — Solarsmith first weapon status roll

[Ordinary controller movie](../tools/portcov/recipes/reachability-solarsmith-first-status.json).
Continue checkpoint 0066 and forge equipment slot 3, kind 9, with
material slot 10, kind 7. The forge consumes the material and gives
kind **9** modifiers **9** and **22**, grade 1, and **1,000 condition**.
Both engines record **159 precise marks**.

Clear the result dialogue, equip slot 3 from Pause Menu page 4, and
make sixteen normal swings on the workshop floor. The first swing
enters `Player_RollFirstWeaponHitStatusLow` (0813E45C) at **8115** and
sets attack variant **12**. The attack collider first carries reaction
bit `0x40000` at **8122**. The bit clears and recurs on later polls.

The strict movie agrees through poll **8785** in scene **2126**,
story **175**, with player life **440** and position **(1152, 256, 1520)**.
The raw checks use the Sol recipe fields with equipment region
`02000710+1f0:10`. Both engines agree from poll **7000** through closing.

## Frontier follow-up — Solarsmith second weapon status roll

[Ordinary controller movie](../tools/portcov/recipes/reachability-solarsmith-second-status.json).
Continue checkpoint 0066 and forge equipment slot 0, kind 3, with
material slot 7, kind 44. Both engines record **159 precise marks**
and **1,000 condition**. The forge consumes the material and produces
kind **6**, with modifiers **11** and **21**.

Assign the result through Pause Menu page 4 and make sixteen normal
swings on the workshop floor. Both engines enter
`Player_RollSecondWeaponHitStatusLow` (0813E4CC) at **8099**, set attack
variant **11**, and carry reaction bit `0x80000` at **8101**. The bit
clears and recurs on later swings.

The strict movie agrees through poll **8769** in scene **2126**, story
**175**, at player life **440** and position **(1152, 256, 1520)**. The
raw checks use the Sol recipe fields with material region
`02000710+16e:2`. Both engines agree from poll **7000** through closing.
