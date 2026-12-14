# Bugs in the original game

Tags: #bugs #glitch #hardware

A running catalog of bugs in the shipped Boktai 3 ROM (U33J, SHA-1 `2651c5e6…`), kept for
speedrunners, glitch hunters and port authors. It lists what the original code does wrong,
what the GBA actually does when it happens, and whether ordinary play can get there.

**What counts.** Behavior of the original code that its authors plainly did not intend:
undefined return values, reads and writes through NULL or wild pointers, calls through bad
pointers, buffer overflows, shifts and divisions out of range, uninitialized data, logic
errors, and dead or unreachable code worth knowing about. **Not here:** differences between
the source port and the ROM that are the port's fault (those go in the lane's note), and
matching concessions. A bug that the GBA happens to resolve harmlessly still belongs here when
another engine (the port, an emulator, a native build) would behave differently: it is the
kind of thing that desyncs replays and TAS movies between emulators.

**How to add an entry.** Give it the next free ID of its class, add a row to the summary table
and a section with the fields below. Name the function exactly as in `symbols/functions.csv`,
in backticks, with its address after it; `python3 tools/buglist.py` checks every such pair (it
runs in `tools/test_all.py`), so renames do not rot this file. Keep **verified** (measured on
the ROM: a harness probe, a `watch`, a replay, a RAM dump) apart from **inferred** (read from
the code). Say "unknown" rather than guess.

Fields per entry: function and address; what the code does; what happens on the GBA (the
value read or written, when known); how to trigger it; whether ordinary play reaches it, with
the evidence (recipe, note, emulator run); exploit potential.

**Reachability.** *yes*: ordinary play from a normal save reaches it (recipe or replay named).
*staged only*: seen only with a staged script block (a synthesized command or argument no
shipped script sends). *no*: shown unreachable from shipped code and data. *unknown*: not
established either way.

**Hardware values.** A read through NULL on the GBA returns the BIOS's last prefetched opcode
(GBATEK: E55EC002 after an interrupt returns, E3A02004 after a system call), the byte or
halfword at `address & 3`. Stores below 00004000 are dropped (BIOS ROM). A read of an unmapped
address returns the CPU's own prefetch (for Thumb code in ROM, the halfword at the load + 4).
The values below come from mGBA 0.10.5, which models these the GBATEK way; none was measured on
a real console.

## Summary

| ID | Function | Address | Class | Reachable in shipped play | Exploit potential |
|---|---|---|---|---|---|
| U1 | `TetherRing_IsTetherNearby` | 08051B70 | undefined return | yes | low: square activation zone instead of a circle (unverified on screen) |
| U2 | `Ivy_InitColorTransition` | 080F1C08 | undefined return | yes (inferred; measured staged) | none known: it is the shipped timing |
| U3 | `FeatherEffectPool_ClipScatterPath` | 08128D24 | undefined return | yes (inferred) | none: cosmetic |
| U4 | `MessageWindow_SetBounds` and 12 more script commands | 08030F20 | undefined return | yes, result never read | none |
| U5 | `Hresvelgr_InitializeProjectilePool` and ~40 creators | 081A4DF0 | undefined return | yes, harmless on GBA | none (desync risk for other engines) |
| U6 | `Hresvelgr_BindSolarRootManager`, `SolarRoot_InitManager` | 081A32E0 | undefined return (a void setter's leftover r0) | yes (verified in scene 3588) | none on GBA |
| U7 | `Hresvelgr_InitHomingShotCollider`, `HresvelgrEffectPool_CreateEntries` | 081A3DA8 | undefined return (a void initializer's return address) | yes (verified in scene 3588) | none on GBA |
| N1 | `Inventory_GetItemUseCondition` | 0816CEA0 | out-of-range read | yes (verified) | none: the result is ignored |
| N2 | `TerrainOverlay_Update` | 08003C20 | stale pointer (use after free) | yes | unknown |
| N3 | `Spider_SelectRouteEntryAwayFromTarget` | 080A4798 | NULL read | yes | unknown: deterministic spider route choice |
| N4 | `Anim_SetSequence` (with `Vanargand_UpdatePartAnimation`) | 08220C8C | NULL then unmapped read | yes | unknown |
| N5 | `AgbRFU_SoftReset` and the wireless stop path | 08244010 | NULL read | yes (verified) | none |
| N6 | `SceneHud_CanOpenSecondarySelection` | 08168E38 | NULL read | yes | none |
| N7 | `Hud_DrawEnergyMeter` and 18 more | 08164480 | NULL reads and writes | yes | none known |
| N8 | `SceneActorRoute_UpdateWaitPhase`, `Route_GetCurrentPointNodeId` | 08130E60 | NULL read | staged only | unknown |
| N9 | `Path_GetPointData` | 0821E76C | NULL read | staged only | unknown |
| N10 | `ProximityVolume_TranslateBounds` | 0821FD3C | wild writes | staged only | none: stores land in BIOS or unmapped space |
| N11 | `Otenko_EnterProjectedIdle` | 081D07D8 | NULL read | staged only | none |
| N12 | `BgGfx_LoadTilemap`, `FloorTrapPool_FindByName` | 08216584 | BIOS word used as pointer | staged only | none |
| N13 | `TutorialOtenko_BeginFadeAnimation` | 081E51A4 | NULL script cursor | staged only | none |
| N14 | `PaletteTransition_UpdateChainWave` | 081D3C90 | out-of-range read | unknown | none: the GBA reads zeros |
| N15 | `NidhoggrDuel_StartRequestedMove` | 0802AAF4 | out-of-range table bound (18 admitted, 18 entries) | no | none |
| N16 | `Count_StartRequestedMove` | 080283BC | out-of-range table bound (40 admitted, 40 entries) | no (inferred) | none |
| N17 | `Count_InitFromScript`, `Count_UpdateFrame`, `Sabata_InitFromScript` | 08028F78 | overlapping target slots and out-of-range writes | no (shipped count is 1) | none |
| N18 | `Sabata_StartRequestedMove` | 0817F444 | out-of-range table bound (17 admitted, 17 entries) | no (inferred) | none |
| N19 | `Hresvelgr_ApplyRequestedAction` | 081A1EA4 | out-of-range table bound (39 admitted, 39 entries) | no (inferred) | none in shipped play |
| N20 | `Ratatosk_InitRequestedState` | 081F63D0 | out-of-range table bound (37 admitted, 37 entries) | no (inferred) | none in shipped play |
| N21 | `PuzzleBlock_Update` | 08005498 | break-effect table has 5 entries for 7 object types | no (inferred) | none in shipped play (a call to an unmapped address if reached) |
| N22 | `SceneActorBehavior_IsNearParticipant` | 08078078 | player loop runs to `gPlayerCount` inclusive; with four players it would read `gPlayers[4]` | no (shipped scripts create at most slots 0 and 1; the extra pass reads a NULL slot, measured) | none |
| N23 | `SceneCharacter_OnStateChange`, `Otenko_OnStateChange`, `Kuro_EnterRequestedState`, `StoryCharacter_EnterPendingState` | 081CC610 | four state hooks admit `nextState` equal to their table's length (96, 34, 24, 14 entries) | no (from the code only: every writer passes a constant inside the table) | none in shipped play |
| N24 | `Otenko_UpdateTransitionFade` | 081CF264 | the finish test reads the transition effect before it is created (NULL) and after it is destroyed (freed task) | no (from the code only: Otenko command 10 is not in shipped scripts) | none in shipped play |
| C1 | `SceneActorRegistry_SetMovementMode` | 08070070 | call through a bad pointer | staged only | crash and reset loop |
| O1 | `ScriptPrompt_ResetDisplay` | 081E0818 | stack buffer overflow | no | none in shipped play (theoretical code execution) |
| A1 | `ActorController_UpdateDecayingVelocity` | 0818351C | shift of 32 or more | yes (verified) | none on GBA; desync on hosts that mask shifts |
| A2 | `Kuro_UpdateJumpToTarget` | 081D1E78 | division by zero | staged only | none in shipped play (freeze on a real BIOS, inferred) |
| I1 | `Sword_InitAttackComponents`, `Otenko_CreateFromScript`, `Mummy_InitCollision`, `AnimSprite_InitLinked` | 080F6F90 | uninitialized struct padding | yes | none: no reader |
| I2 | `CountAi_Dash` | 08023FE8 | uninitialized grab-box heights | yes (inferred) | none: only x and z are compared |
| I3 | `Dog_UpdateCollisionBounds` | 080DEA7C | wide attack collider has an uninitialized vertical extent | yes (inferred from the trail attack replay) | unknown |
| I4 | `ActorPhase_UpdateTimedFlicker`, `ActorPhase_UpdateReverseFlicker` | 080F7868 | Axe flicker toggles an uninitialized flag | yes (inferred from ordinary forward flicker) | none: palette only |
| I5 | `VanargandHead_InitFromScript` | 081F1C2C | the registered body copies unset stack coordinates | yes (verified in scene 6322) | target metrics use inherited coordinates |
| I6 | `DamageController_Update` | 0800C878 | hit and defeat scripts get an unbuilt argument descriptor | no (no shipped script creates actor 55C2) | unknown |
| I7 | `SceneActorAttachment_SelectOffsets` | 0807C644 | the Spider's "gave up the chase" bubble gets unset stack offsets (z = a code address, staged); two shared reaction handlers do the same for the Spider, Octopus, Ivy and Axe | unknown (not replayed for any of them); Slime and Tentacle no (behavior 9 never entered) | none: cosmetic |
| D1 | `BatFlock_CreateTask` | 080111A8 | unused object | no | none |
| D2 | `TextSequence_OnDestroy` | 081D7290 | unreachable state | no | none |
| D3 | 750 functions never called | | dead code | no | none |
| D4 | `LinearMote_Create` | 0812D7D0 | dead code (a self-contained pool) | no | none |
| D5 | `Clock_CheckRtcDate` | 082290F4 | dead retry (`Clock_WaitCycles` never runs) | no | none |
| D6 | `Armor_UpdateAlignedStrikeDecision` | 08189D04 | unused enemy kinds (Armor kinds 10, 14, 15) | no | none |
| D7 | `StatusPanel_BeginAccountSelection` | 0816A578 | dead code (16 functions: an account quantity panel) | no | none |
| D8 | `SceneHud_DispatchSelectedAction` | 0816FB0C | unused item action kinds 10-14 (38 functions, with the Health burst effect) | no | none |
| D9 | `SpreadShot_Create` and 956 more | 08125928 | dead code (no reference chain from the entry or any data word) | no | none |
| D10 | `Engine_SoftResetFromScript` and 192 more script commands | 08227D64 | script commands no script uses (58 more functions; 300 staged-only credits) | no | none |
| D11 | `CollectionBook_RefreshPage` | 08213508 | dead call (page-changed flag always 0) | no | none |
| D12 | `PassageBarrier_InitializeFromScript` | 080506CC | unused cell gate kinds (5 functions; candidate, not counted) | no (inferred) | none |
| D13 | `Player_UpdateChargedBurst` | 08144408 | unused player sequence 16 (13 functions: the charged burst) | no | none |
| D14 | `Sprite_RenderCameraRelativeList` | 08214D20 | unused render set (`-v` never nonzero; 4 functions) | no | none |
| D15 | `PuzzleBlock_UpdateObjectFlash` | 0800542C | unused puzzle block flag bit 2 | no | none |
| D16 | `PuzzleBlock_PlayObjectSplashEffect` | 08004A34 | dead table entry (type 1 never reaches mode 3) | no | none |
| D17 | `LightFixture_UpdateRouteMotion` | 08008F00 | unused light fixture motions (`-r`, `-t`; 2 functions; candidate, not counted) | no | none |
| D18 | `FallingObject_ReceiveHit` | 0800CBAC | unused falling object collider (`-f` bit 0) | no | none |
| D19 | `FallingObjectManager_ClearGlobal` | 0800CBA0 | dead code (verified) | no | none |
| D20 | `AnimatedHazard_Noop` | 08012134 | dead table entry (hazard state 0 never dispatched) | no | none |
| D21 | `EffectManager_ClearGlobal` | 0800A800 | dead code (no reference; candidate, not counted) | no | none |
| D22 | `SlidingDoors_SetActive` and 3 more | 0801E630 | unused sliding door messages 2-5 (3 counted; `Lock` a candidate) | no | none |
| D23 | `SlidingDoors_ClearSelection` | 0801EBE4 | dead code (no reference; candidate, not counted) | no | none |
| D24 | `SceneCommands_CreateOrbitingParticles`, `SceneCommands_FadePalette` | 08020FE4 | unused screen commands 2 and 4 (candidate, not counted) | no (inferred) | none |
| D25 | `FloatingEffect_RiseAndShrink` | 08016B78 | unreachable state in single-player play (candidate, not counted) | no in single-player; link play unknown | none |
| D26 | `ImpactParticleGroup_UpdateFrozen` | 08014330 | paused branch of a list-10 task (candidate, not counted) | unknown (a same-pass pause not ruled out) | none |
| D27 | `NidhoggrDuelMove_ScriptStand` and 9 more | 0802A758 | unused NidhoggrDuel scene commands 1, 10, 30-32 and `-D 0` (candidate, not counted) | no (inferred) | none |
| D28 | `NidhoggrDuelMinion_UpdateInactive` | 08045F44 | dead table entry (minion state 0 never dispatched) | no | none |
| D29 | `StagedEffect_WaitForScript`, `StagedEffect_CheckScriptCompletion` | 0804D910 | unused staged effect `-O` script wait | no | none |
| D30 | `TetherActor_BeginKindFourStateTen` and 3 more | 0804A0A4 | unused coffin kind 4 (warp-circle display states 9 and 10) and the no-`-k` default | no | none |
| D31 | `ContactActor_UpdateRandomWalk`, `ContactActor_UpdateInactive` | 0804331C | unused Count contact-pool states 3 and 8 | no (inferred) | none |
| D32 | `CountBats_UpdateIdle` | 080441CC | unused Count bat state 0 | no (inferred) | none |
| D33 | `Vorn_UpdateAnimationRetries` | 080AFBF4 | the initialized retry count cannot become positive | no (retry branch) | none |
| D34 | `Mummy_TryDirectPursuit` | 080D6608 | same-cell route request follows a same-cell early return | no (second branch) | none |
| D35 | `SceneActorTarget_FindNearbyPlayer`, `SceneActor_FindNearbyPlayerTarget` | 080EC024 | player scan loop can only inspect slot zero | unknown (single-player: no effect; link play needs a peer) | none in single-player; link effect unknown |
| D36 | `ActorPhase_UpdateAcceleratingTrail`, `Axe_UpdateDamageSpin` | 080F8010 | Axe trail tests for wrap before narrowing the angle | no (wrap sound branch) | none: audio |
| D37 | `Sabata_UpdatePresentation` | 0817F9C0 | constant palette selector makes three restore branches unreachable | no (three alternative banks) | none: cosmetic |
| D38 | `Armor_UpdatePartOrbit` | 0818CB30 | the orbit timer can only select the lunge | no (wave and spinning transitions) | none |
| D39 | `Hresvelgr_UpdateTetherSequence` | 0819D84C | the tether action skips the animation in state 3 | no (state 3) | none |
| D40 | `Vanargand_Init` | 081AE0C0 | the two intro modes' field assignments are overwritten | no (initial value 1 has no surviving use) | none |
| D41 | `Vanargand_UpdatePartPairedStrike` | 081B1F74 | the paired strike bypasses three retained phases | no (verified in scene 6165) | none |
| D42 | `WarpCircle_RaiseLift` and 3 more | 08052660 | unused warp circle raise, disabled and retract states | no | none |
| D43 | `HitSwitch_UpdateBobbing` and 2 more | 08054410 | unused bobbing hit switch (`-t` always 0) | no | none |
| D44 | `Armor_UpdateAlignedStrikeDecision` and 2 more | 08189D04 | the D6 Armor kinds 10, 14, 15, verified as a group | no | none |
| D45 | `Nidhoggr_UpdateRetreat` | 08196674 | unused Nidhoggr behavior 7 | no | none |
| D46 | `Nidhoggr_UpdatePartAnimation1E` and 3 more | 08192C18 | unused Nidhoggr part states 0x28, 0x29, 0x30, 0x31 | no | none |
| D47 | `Nidhoggr_ApplyPartDamage` | 08193D34 | the parts' grab callback: every part target keeps flag bit 0, which the grab finders skip | no (candidate) | none |
| D48 | `StoryCharacter_ProcessDirectionMessages` | 081C6780 | debug leftover: pressing B sends the character walking to a random point in a fixed 1024-unit square | no (from the code only: its only creator is script key BD3D, which no shipped script uses) | none in shipped play |
| D49 | `SabataMove_HitRecoil` | 0817E424 | an unused Sabata move (one of D3's never-called functions) | no | none |
| L1 | `SunClock_TickFrame` | 08228848 | logic (calendar carry) | yes (verified) | none seen: lasts one frame |
| L2 | `Hresvelgr_PlayNearestPointTravel` | 081A0B20 | call with a missing argument | yes (inferred) | none |
| L3 | `SceneStimulus_FindExclusionRegionSlot` | 0822B9E4 | logic (slot 0 reads as found) | unknown (shipped scripts add one id at a time) | none known |
| L4 | `SlidingDoors_ScriptDeactivate` (with scene 3141's scripts) | 0801E820 | logic (release lost before a scheduled raise) | yes (verified, two ordinary-play movies) | puzzle skip: the 3141 weight switch needs no weight |
| L5 | `Solar_OnTimerInterrupt` | 08243D28 | race (handler not reentrant, but nests) | yes (verified) | none: the sun intensity reads 1-2 off |
| L6 | `SceneHud_BeginRandomActionReturn` | 0816DC78 | logic (two random draws for one result) | yes (code run in ordinary play; mismatch inferred) | none: the icon can show the other stick |
| L7 | `TetherActor_UpdateFollowingState` | 0804BB30 | logic (x compared with the home's z) | yes (inferred from the code; the coffin escort) | low: when a left coffin starts its crawl-home countdown |
| L9 | `FloatingItemEffect_Spawn` | 08017044 | logic (clears bit `item` instead of the slot's) | unknown | none known: cosmetic |
| L10 | `SceneActorControl_TryActivateNearby` | 080674F0 | logic (coffin test `parameter < -1`, never true) | no (inferred) | none: a coffin never rides a control slot |
| L11 | `Bee_BuildMovementCurve`, `Ghost_BuildMovementCurve` (and `RouteSpriteActor_PlanWanderPath`) | 0809345C | the Z tangent also offsets X | yes (inferred from ordinary movement; callers replayed; the third copy measured in Crossover Battle 2) | none known |
| L12 | `Ghost_UpdateFacingTrigger` | 080997F8 | dialogue facing check rejects adjacent octants 7 and 0 | yes (inferred from shipped scene and terrain) | none known |
| L13 | `Spider_SelectRouteEntryAwayFromTarget`, `Vorn_SelectRouteAwayFromTarget` | 080A4798 | skipping the current waypoint stalls the route scan | yes (verified, `pilot-continuous`) | none known |
| L14 | `Golem_UpdateChargeWindup` | 080C6F58 | charge dust reuses the X component for Z | yes (inferred from an ordinary replay and control dispatch) | none: cosmetic |
| L15 | `SceneActorControl_SelectBehaviorByTargetAngle` | 080B6BA8 | target bearing doubles as the Skeleton's attack angle limit | yes (verified, `pilot-continuous`) | none known |
| L16 | `SabataMove_Bitten`, `Sabata_UpdatePresentation` | 0817E378 | the hit state and presentation both decrement one timer | yes (inferred from `pilot-sabata-dark-fang` and the call order) | none: visual timing |
| L17 | `ActorMarker_InitMovingSprite` | 081811F0 | a defeat marker's upward velocity goes to a different particle | yes (verified, `pilot-continuous`) | none: cosmetic |
| L18 | `Nidhoggr_CreateCutscene` | 08197890 | all three initial camera coordinates are stored in X | no (the shipped spawn omits the coordinates) | none in shipped play |
| L19 | `Nidhoggr_UpdateOneShotAnimation15` | 0819272C | a flyby effect uses the other row's foreground sequence | yes (verified, `pilot-nidhoggr-deck-flyby` inputs) | none: cosmetic |
| L20 | `Math_ClampShortArrayAroundCenters` | 0819B410 | the range pointer is replaced with the center pointer | no (unused helper) | none |
| L21 | `HresvelgrEffectPool_UpdateEntry` | 081A39E0 | homing turns wrap with 255 instead of 256 | yes (verified in scene 3588) | trajectory changes |
| L22 | `Hresvelgr_EmitImpactExplosions` | 081A4AB4 | the scatter mask confines explosion offsets to two Z values | yes (verified in scene 3588) | altered blast placement |
| L23 | `VanargandAttack_PickFromRow` | 081A7C10 | the fallback selects the first attack transition twice | yes (verified in scene 6165) | altered attack order |
| L24 | `Vanargand_UpdateChargeBeam` | 081ABA64 | finishing a charge enters a debug-position update | yes (verified in scene 6165) | small change to boss position |
| L25 | `Vanargand_UpdatePartLeap` | 081B4DA4 | the descent signals completion before landing | yes (verified in scene 6165) | defeat animation skips the landing |
| L26 | `SpriteTrail_InitPassiveCollider` | 081F2838 | projectile spawn copies X into all three collider coordinates | yes (verified in scene 6322) | one update at the wrong position |
| L27 | `SpriteTrail_InitPassiveCollider` | 081F2838 | recycling a trail adds another collision-list link | yes (verified in scene 6322) | collision scheduling and memory overhead |
| L28 | `Statue_InitializeFromScript` | 08204230 | a Statue spawned already destroyed still runs its attack state | no (inferred: only challenge rooms respawn wrecks, and none places a Statue) | none in shipped play |
| L29 | `ProjectileEmitter_UpdateAttack` | 08210180 | swapped thresholds leave the middle pulse speed unreachable | yes (inferred from the shipped spawn values) | none: cosmetic |
| L30 | `AxeArmor_UpdateAttackTiming` | 08204D84 | without a schedule the attack never reaches its firing frame | no (every shipped Axe Armor has a schedule) | none in shipped play |
| L31 | `AnimatedHazard_WaitForPlayer`, `AnimatedHazard_EmitWarning` | 08012138 | the state and the update both advance the hazard timer | yes (verified: Count, recipe `count-3247-bat-curtains`) | none: timing |
| L32 | `Projectile_AdjustHeading`, `MotionPool_AdjustHeading`, `OrbitEffect_AdjustHeading` | 081FD4C0 | the homing turn compares against `+step` on both sides, so the heading never settles | yes (verified: Ratatosk's homing shot, recipe `ratatosk-defeat`) | none: aim jitter |
| L33 | `Packet_QueueFromScript` | 0802E3BC | the full-page test indexes the counts with a count, so a third packet in one frame is dropped | unknown (no procedure sends more than two in one run; 22 replays queue one at a time) | none known |
| L34 | `Actor_SetMirroredEightWayAnimation` | 0802DC18 | the keyframe branch multiplies the actor's facing by the stride instead of the frame index | no (every keyframe actor's eight-way entries have stride 1) | none in shipped play |
| L35 | `TetherActor_UpdateReverseDirectedState` | 0804D270 | the coffin's position is overwritten with the drag target before the two are compared, so a drag never counts as movement | yes (verified: recipe `pilot-ancient-tree-pile-driver-escape`) | none: no drag dust or sound while Django pulls the escaping coffin |
| L36 | `AreaEffect_AccumulatePlayerResource` | 0804E618 | in the Sol Trance the stored remainder is multiplied by 4 every frame instead of the frame's gain, so energy pays out at about 4/3 a frame whatever the sun level, and a leftover remainder keeps paying with no light | yes (verified: recipe `pilot-sabata-solar-flare`, energy already full there); the no-light refill staged only | medium: about 10 to 16 times the intended refill rate in a Sol Trance in sunlight |
| L37 | `PileDriverSubject_ApplyContact` | 0805CCF0 | a hit weaker than a Pile Driver generator counts 1, a hit of exactly its power counts 0 (the clamp tests `< 0`, not `<= 0`) | unknown: staged only (equal power measured with the generator's power poked); shipped hits measured at differences of 27 and 54 | low: a shot of exactly the generator's power never charges it |
| L38 | `BouncingBomb_TickActive` | 08068BE4 | the bounce's stop test and the "still moving" test add the signed velocity components (`|x + y + z|`), so the rising y cancels a negative x or z, and x cancels z on one diagonal | yes (verified, `bank0046-nidhoggr-duel`) | low: a bomb heading toward -x or -z stops a bounce early; at a bounce's apex on the diagonal it hangs a frame |
| L39 | `SceneActorQuery_FindNextInBox` | 0806F06C | an actor with status bit 0x400 (Ghosts, Bats, Bees, Crows, Ivy, ...) is skipped before the scan cursor moves past it, so the scan finds it again 20 times and ends: no actor after it is seen | yes, the stall (measured in scene 3611); no lost result: no shipped floor-trap room has both a flier and a walker | none in shipped data |
| L40 | `SceneActorMovement_UpdateAnimationAndTerrain`, `SceneActorMotion_Update` | 08074EB0 | with no motion, one updater counts a monster as moved only if both x and z changed, the other only if neither changed; a displacement can skip the pit and hazard cell checks | inverted copy yes (measured: bit set on every standing frame, not on spawn frames); one-axis case unknown | none known |
| L41 | `Collision_CalculateDamageResponse`, `Collision_CalculateElementalResponse`, `SceneActorReaction_HandleColliderContact` | 0821FF8C | "facing the same way" test compares two byte angles without the wrap at 0 | ordinary damage copy: yes, the test runs (42 compares, 21 bonuses in `pilot-axe-3998-fight`), a pair across 0 not observed; link copy: link battles only; monster copy: unknown | the back-hit bonus (+25%, link 1.5x) and a stun are missed across angle 0 |
| L42 | GCL proc 1074 (sun bridge trigger, Ancient Tree) | 08DE14F4 | the trigger writes `$sun_bridge_active = 1` (GCL operator B6, assignment) where a test (`==`, AB) was meant, so stepping on the tile in the frame the light arrives keeps it hidden | yes (reported in mGBA from a staged room entry on retail U33J, `notes/sun_bridge_2026-12-12.md`; not rerun in review) | low: Django falls through a bridge tile |
| L43 | GCL proc 2019 (Kid's photo count) | 08DF8665 | the counting loop uses logical AND (operator B5) on the whole photo mask and one bit, so any one photo counts as all 27 | yes (reported: 8 mGBA runs over 4 masks, `notes/photos_2026-12-12.md`; not rerun in review) | none: Kid gives the full-collection line (text 3175) too early |
| L45 | `Terrain_StepTowardCellBoundary` | 0821D178 | a straight step toward -x or -z stops on the cell's own low edge, so the next step never leaves the cell and the segment test reports "blocked" | yes (measured: 158 of 161 straight -z walks stuck in `pilot-sabata-defeat`) | low: Sabata (and Spider, Golem) misjudge reach due -z or -x |
| L46 | `Player_ModifyValueByMissingLife`, `Player_ModifyValueByRemainingLife` | 0813E1D8 | the missing-life ratio is an integer division taken before the multiply, so it is 0 whenever life > 0 | modifier 2: yes (measured: life 65/220 in `b40-frost-axe-outcome`, bonus exactly n/4); modifier 3: no descriptor carries it | none: a flat +25% instead of a life-scaled bonus |
| L47 | `Player_CalculateTotalAttackPower` | 0814A7D8 | for swords (action modes 0-2) re-applies the stat modifiers that `Player_CalculateActionStat` already applied | unknown (from the code only: needs a sword with modifier 2 or 17; no bank save has one, and the replays that run the function had no modifier installed in modes 0-2) | low: HUD figure and two attack paths differ from the normal swing |
| L48 | `Player_UpdateGrabMotion` | 0814C3A4 | the heal number for a drain that reaches max life is computed after the life was raised (always <= 0), so no number shows | yes (measured twice: `pilot-hresvelgr-dark-fang`, a bite heals 75 and shows nothing) | none: cosmetic |
| L49 | `Player_UpdateSustainedSpinAttack` | 0814EEE0 | stops the "no energy" sound (0xD5) where every sibling plays it | unknown (from the code only: special attack 11 with too little energy; no recipe runs the function) | none: no buzzer |
| L50 | `Player_UpdateAttachedAttackCharge` | 0814F328 | the second charge tier repeats the first tier's values (tier 1, recoil 30) | unknown (from the code only: weapon kind 0x30, no recipe) | none known |
| L51 | `ScenePool_ApplyMotionInput` | 0811CD70 | braking sets forward speed from half the lateral speed instead of half its own | yes (measured: the braking branch runs 355 times in `pilot-vanargand-head-chase`) | unknown: the on-screen effect was not measured |
| L52 | `SceneryMotion_SteerXZ`, `SceneryMotion_SteerXY` | 081B89C0 | the arrival step's exact landing offset is overwritten by a full step, so the mover stops past its target | yes (measured: `bank0070-vanargand-drain`, two arrivals stop 7 and 0 units from the target with step 12) | none: cosmetic |
| L53 | `LootDepositCallbackPool_RefreshHealthDisplay` | 081056A0 | a hit before the player comes in range releases the two-spawn burst without setting the "burst released" flag, so every such hit spawns again | unknown (from the code only: needs a hit from beyond the trigger range) | low: extra spawns |
| L54 | `Player_UpdateTargetMotion`, `PlayerCue_UpdateTargetDash`, `PlayerCue_UpdateAlternateFormChange` | 0814B1F8 | a phase counter is advanced twice per frame, halving timeouts and skipping frame-0 setups | yes for the first two (ledger); the third unknown. The doubled count itself is from the code only | none known |
| L55 | `PlayerCue_Motion7Variant7` | 0815B968 | in action modes 3-5 it runs `PlayerCue_Motion7Turn` and then overwrites what it set (missing `else` or `return`) | unknown (from the code only; no coverage) | none known |
| L56 | `ActorMotion_SetKnockback` | 0811FCB4 | all three delta components use the x difference | no (from the code only: the collider that calls it is never inserted) | none |
| L57 | `Player_BeginInterpolatedMovement` | 08159C0C | tests sequence 0x18 where the state it enters and its follow-ups use 0x19 | the function yes; the wrong case not seen (measured: three Ratatosk replays enter it in sequence 0x1D, where the test does no harm) | none known |
| L58 | `Count_StepPattern` | 08022D24 | the Count's attack patterns have four rows of eight steps, but the row index is never written, so only row 0 runs | yes (measured: fight kind 0, 48 steps in Lifeless Town, always row 0) | none: rows 1-3 never play |

## Undefined return values

A non-void function that ends without `return` hands its caller whatever is left in r0. The
decomp keeps the original form and writes the value the GBA leaves under `#ifdef UBFIX`
(`grep -rn UBFIX src`; `tools/port_fallthrough.py` lists the class).

### U1. `TetherRing_IsTetherNearby` (08051B70): the ring is a square

* **Code.** Tests whether the tether (the coffin being dragged) is near a tether ring: returns 0
  when `|dx| > 127` or `|dz| > 127`, 1 when `dx*dx + dz*dz <= 16383`, and otherwise falls off
  the end.
* **GBA.** r0 still holds the result of `TetherActor_GetPosition`, a non-NULL EWRAM pointer, so
  the caller sees "nearby". The test is therefore a 255 x 255 square: in its four corners (both
  `|dx|` and `|dz|` about 91-127) the circle test fails and the function still says yes.
  Diagonal reach is about 180 units instead of 128.
* **Callers.** `TetherRing_TickActive` (entering the ring runs the ring's enter script, the
  palette blend and sound 0x198; leaving runs the leave script) and
  `TetherRing_InitializeFromScript`. `WarpCircle_IsTetherNearby` and `FloorTrap_IsTetherNearby`
  do not share the bug (both return on every path).
* **Reachable.** Yes. Returning 0 here desynced the port from the ROM in scene 3148 at t77
  tick 263,558 (ordinary new-game replay), so the corner path runs in normal play.
* **Potential.** Low to moderate, unverified: a ring counts the coffin as inside from a corner,
  which may save positioning. No on-screen demonstration has been captured; to show one, put
  the tether at about (100, 100) from a ring emitter and probe r0 at 08051BCE (expect a 0200xxxx
  pointer, not 1). Source: `notes/unintended-behavior-catalog.md`.

### U2. `Ivy_InitColorTransition` (080F1C08): the first color step counts as a whole pulse

* **Code.** A color-phase callback that sets up the color ramp and installs the next phase; it
  never writes a return value.
* **GBA.** r0 is still its argument `p` (0200F224 in the measured run).
  `Ivy_WaitForPrimaryActionCompletion` (080F26B0) tests the low byte (0x24), nonzero, so the
  first step already reports the pulse complete.
* **Effect.** The Sword monster's warning pulse is half as long as the code intends: on the
  ROM its dash starts 40 polls earlier than with a clean 0 (`notes/ledger-rebuild-3_2026-12-06.md`
  section 2, harness `watch 200ff74:4`, frame 1940, `strb` at 080F26D4).
* **Reachable.** Yes, every time (deterministic). Measured on `staged/DB8D` (Sword created by a
  staged block); the Sword is created in shipped play by scene 4649. The Ivy child objects
  (`src/monsters/ivy/child_group.c`) install the same callback; their effect was not traced.
* **Potential.** None known: this is the timing every player has seen.

### U3. `FeatherEffectPool_ClipScatterPath` (08128D24): feather scatter test

* **Code.** Walks terrain cells from a source cell to a target; returns 1 when a wall or rise
  is hit, and falls off the end when nothing is in the way.
* **GBA (inferred from the disassembly).** At the normal loop exit r0 holds the last
  `TerrainModifiers_FindCellOverride` result: NULL (the intended 0) unless the cell has a
  terrain override, in which case the caller `FeatherEffectPool_SpawnGroundScatter` drops that
  feather spot. When source and target are the same cell, r0 is whatever the BIOS `CpuSet`
  call left (not measured).
* **Reachable.** Yes wherever feathers scatter (inferred). **Potential.** None: cosmetic.

### U4. Script commands with no return value (result never read)

Each is a GCL command whose C does not return a value; the script VM stores r0 as the
command's result. Shipped scripts never read these results: the 27 commands that shipped
scripts use as operands (`{ command KEY }`, the only form that reads the result) all return a
value in C (`notes/port-differences-2_2026-12-06.md` section 2). Harmless in shipped play.

| Function | Address | Value left on the GBA |
|---|---|---|
| `MessageWindow_SetBounds` (via 930F) | 08030F20 | 08030F91 (measured, staged) |
| `TextState_SetString` (via FEA2) | 08032CD4 | 020034AC (measured, staged) |
| `TriggerManager_DestroyAllOfType` (via 90B4) | 08008950 | 0200F594 (measured, staged) |
| `Trigger_MoveDropsByItem` (via FD86) | 0800899C | 0200F594 (measured, staged) |
| `Inventory_RemoveAllItemsOfKindFromScript` | 0822CFD0 | last `Inventory_RemoveItem` result |
| `ScriptUtility_SetPauseLatch` | 08056D24 | the caller's r0 |
| `GameState_HasEquipmentFromScript` | 0822E530 | 0 (the failed `Script_SeekToKeyword` result: correct by luck) |
| `Script_ConsumeOptionalKeywordValue` (A7CE, void) | 081D53A0 | 082255A7 (left by `Script_InvokeRegistryCommand`) |
| `PileDriver_WriteScriptStatus` (1722, void) | 0805C564 | 082255A7 |
| `PuzzleBlock_SwitchPaletteFromScript` (B76C; returns -1 only on failure) | 08005D30 | the last call's r0 (`AnimData_SelectPaletteBank` or `Sound_PlaySong`; ROM check, not measured) |
| `SlidingDoors_Append` (via D4E3 `SlidingDoors_ScriptAppend`, which returns its result; -1 only on failure) | 0801E184 | the placement initializer's r0 (`SlidingDoors_InitPlacement`, `InitLiftPlacement` or `InitSlotPlacement`; ROM check, not measured). The 3 shipped uses (procedures 1098, 1102, 1185) are statements |
| `Actor_EndScriptControl` (command 43D6) | 0802E5E8 | the `-i` value (r0 from the last `Script_GetKeywordValue`, which neither store path touches; ROM check, not measured). The 2 shipped uses (procedures 1696 and 1815) are statements |
| `HitSwitch_AddFromScript` (command 1E98, declared with a result) | 08054B64 | 08054B77: `HitSwitch_InitEntryFromScript` (void) ends in `pop {r0}; bx r0`, leaving its own return address (ROM check, not measured). The one shipped use (procedure 1090) is a statement |

Sources: `notes/staged-frontier_2026-12-06.md` "Port versus ROM differences found".

### U5. Creators and initializers that fall off (harmless on the GBA)

About 20 object initializers (plus a few commented one by one) end without `return`; their creators kill the object when the
result is `< 0`. On the GBA r0 is left over from the last call (a ROM or RAM address or a small
positive value), never negative, so every object survives. Another 17 factories fall off only
when `Task_Create` returned NULL, where r0 is already 0. `grep -rn "creator only tests" src`
and `grep -rn "only when Task_Create failed" src` list them. Worth knowing because a compiler
that does not keep r0 breaks them: the port killed `Hresvelgr_InitializeProjectilePool`'s pool
at creation, so the Hresvelgr boss never dropped impact projectiles and its random travel
targets shifted (`notes/port-differences_2026-12-06.md` section 1). Notable members:
`Hresvelgr_InitializeProjectilePool` (081A4DF0, r0 from `Anim_SetKeyframes`),
`MuspellHead_InitializeFromScript` (0820212C), `ModifierMenu_CreateTextWindows` (080413E0,
r0 = 08041453), `SceneMessages_Enqueue` (080209D0, r0 = the receiver; no caller reads it),
`Wireless_EnqueuePacket` (08224E0C, `CpuSet`'s leftover), `ColliderSprite_Destroy` (082323DC).

### U6. `Hresvelgr_BindSolarRootManager` (081A32E0) and `SolarRoot_InitManager` (081B8098): the manager's status comes from a setter

* **Code.** `src/bosses/hresvelgr/Hresvelgr_SetLinkedActor.c` defines a
  void setter for Hresvelgr's Solar Root manager pointer. The initializer
  in `src/objects/solar_roots/SolarRoot_InitManager.c` declares the setter
  as returning a signed status and returns that result. Its caller
  `SolarRoot_CreateManager` (081B80BC) kills the task if the result is negative.
* **GBA (verified).** The ROM adds 0x420 to the actor pointer in r0,
  stores the manager through it and returns with r0 still holding the
  address of that field. In the stock save-0023 replay with
  `pilot-hresvelgr-full-battle` inputs, the setter left 0200D8E4 in r0
  at harness frame 1464. The creator compared the same positive value
  against zero and kept manager 02011474.
* **Reachable.** The first shipped Solar Root placement in the fight
  in scene 3588 binds the manager through this path. The GBA field address
  is positive for the live actor.
* **Port and potential.** Under `UBFIX`, give the call the setter's
  actual void signature and return an explicit success status after
  binding. This preserves the creator's branch for a live actor.

### U7. `Hresvelgr_InitHomingShotCollider` (081A3DA8) and `HresvelgrEffectPool_CreateEntries` (081A3E48): the pool checks an incidental return address

* **Code.** `src/bosses/hresvelgr/Hresvelgr_InitHomingShotCollider.c`
  defines a void collider initializer. The entry loop in
  `src/bosses/hresvelgr/HresvelgrEffectPool_CreateEntries.c` calls it
  with a signed return type and passes the last slot's result back.
  `HresvelgrEffectPool_Initialize` (081A3F04) treats a negative value
  as setup failure.
* **GBA (verified).** The collider initializer ends with `pop {r0}` and
  `bx r0` at +0x8C. During the save-0023 ROM replay with
  `pilot-hresvelgr-full-battle` inputs, the pool check at 081A3F4C
  compared 081A3ED3 against zero at harness frame 1463. This is the
  Thumb return address from the last slot's collider setup.
* **Reachable.** The shipped boss initializes this pool in scene 3588.
  The adjacent address within the entry initializer is positive, so
  the pool survives. The signed result has no other consumer.
* **Port and potential.** Under `UBFIX`, call the void initializer with
  its declared signature and make successful entry initialization
  explicitly return zero.

## NULL, wild and out-of-range reads and writes

### N1. `Inventory_GetItemUseCondition` (0816CEA0): empty item slot, index -1

* **Code.** `(gItemActionDefinitions[index * 8] & 0xF0) >> 4`, the item's use condition.
* **GBA (verified).** Confirming an empty bag slot passes item -1; the load at 0816CEA6 reads
  halfword 282F from 08E61270, 16 bytes before the table: condition 2 (life below maximum).
* **Trigger.** Item bag from San Miguel (checkpoint `0007.sav`), Use, move down three rows in
  the first column (down from the bottom row wraps to the top), up to the empty bottom slot,
  A. Replay: `tests/glitch/empty-item-use.txt`.
* **Reachable.** Yes. **Potential.** None: the confirm handler also rejects the empty ID
  before opening the prompt; inventory, life and screen were identical before and after.

### N2. `TerrainOverlay_Update` (08003C20): a destroyed body stays in the overlay

* **Code.** Walks the terrain overlay's actor table; an entry is not removed when its body is
  unregistered.
* **GBA (verified once).** After `Armor_Destroy` (0818ADB4) unregistered the Bronze Armor's body
  in scene 2803, the reward reused its storage; at 08003D00 the ROM kept the stale body in r4
  and read 800010E0 as its sprite pointer (an unmapped mirror of the BIOS area).
* **Reachable.** Yes: an ordinary autopilot run through the Bronze Armor reward
  (`notes/autopilot-continuous_2026-11-26.md`). The port, which traps there, skips stale
  entries under `UBFIX` and then matched the ROM to the seal chamber.
* **Potential.** Unknown. What the overlay draws for the stale entry on the GBA was not traced.

### N3. `Spider_SelectRouteEntryAwayFromTarget` (080A4798): spider with no target

* **Code.** Aims away from `tracking.target`, which is NULL when it runs from
  `Spider_ApproachRouteProbe` (080A2F2C) or `Spider_UpdateLandingMotion` (080A2AEC).
* **GBA (verified).** `target->position.x` and `.z` read 0000000C and 00000010: 0xC002 both
  (low half of E55EC002), every time, in a harness probe of room 3498's spiders. The spider
  therefore aims away from the fixed point (-16382, -16382), not from the player.
* **Reachable.** Yes (room 3498). **Potential.** Unknown; the choice is deterministic, which
  could make spider routes predictable. Source: commit `57c1467e01`.

### N4. `Anim_SetSequence` (08220C8C): animation with NULL data

* **Code.** With `data` NULL it reads `entry->offset` from address 6 (E55E), then reads the
  frame command at 0000E55E (the inlined DisplaySequence_ReadCommand).
* **GBA (verified).** 0000E55E is unmapped: the CPU's prefetch, 4008 (probe 08220D02), so the
  frame weight is 8. Same in `Vanargand_UpdatePartAnimation` (081A72E8): reads at
  0000E55E-E6DC give 8228, 4010, 4010, 4008 (`notes/ledger-rebuild-3_2026-12-06.md` section 4).
* **Reachable.** Yes: `b29` poll 1951 (ordinary); `bank0085-dream-strike` poll 15945 (ordinary).
* **Potential.** Unknown. The values are fixed opcodes, so the effect is deterministic on hardware.

### N5. `AgbRFU_SoftReset` (08244010): soft reset with no wireless session

* **Code.** `System_ShutdownAndSoftReset` (08224FA4) stops the wireless adapter even if
  `rfu_initializeAPI` never ran, so `gSTWIStatus` is NULL.
* **GBA (verified).** `timerSelect` reads 0x5E (latch byte), so the "timer" is unused I/O at
  04000278 whose reads return the next opcode (2811) and the wait ends at once;
  `AgbRFU_checkID` (08248284) reads 0xA0 after the SWI and gives up after 64 tries;
  `STWI_poll_CommandEnd` (08244174) reads `sending` = 0x02 and does not wait;
  `Sio32IDInit` (08248338) clears no timer interrupt. Stores through NULL are dropped.
* **Trigger.** Any soft reset (for example No after a game over) without a wireless session.
* **Reachable.** Yes (`pilot-vanargand-head-chase-quit`, bank 0071;
  `notes/port-differences-2_2026-12-06.md` section 1). **Potential.** None.

### N6. `SceneHud_CanOpenSecondarySelection` (08168E38): field read before the NULL test

* **Code.** Reads `owner->actionMode` and only later tests `owner` for NULL.
* **GBA (verified).** Reads 00000418: 02 (probe 08168E4C), not 6, so the code falls through to
  the NULL test and returns 0, the intended answer.
* **Reachable.** Yes (83,417 reads in five ordinary recipes, first `b29` poll 7305).
  **Potential.** None.

### N7. Other NULL accesses in ordinary play with no known effect

From the wild-access scan (`notes/port-differences-3_2026-12-06.md` section 4: seven long
ordinary recipes and the 31 staged ones). Reads see the BIOS latch, stores are dropped; with
that model the port agrees with the ROM everywhere these run.

| Function | Address | Access | First seen |
|---|---|---|---|
| `Hud_DrawEnergyMeter` | 08164480 | ld 00000418, 00000020 | t77 poll 136715 |
| `Hud_DrawWarningMeter` | 08164864 | ld 00000457 | t77 poll 136715 |
| `ActionRecord_CopyFromEntry` | 0822D764 | ld 00000000-0C | all 38 recipes, poll 1398 |
| `Player_EvaluateItemStatA` | 08159030 | ld 00000000 | all 38, poll 1398 |
| `Player_InitVisualState` | 0813D34C | st 00000006, 0000000C | all 38, poll 1398 |
| `m4aSoundInit` | 0822FE60 | st 0000000B, 00000018 | boot |
| `m4aMPlayStop` (and `MPlayStart`, `m4aSongNumStop`) | 082307A8 | ld 00000000, 00000034 | all 38 |
| reverse-resistance code in `src/player/player_visuals.c` | | ld and st 00000452-55 | 21 recipes |
| `Task_Kill` | 0821A0C0 | ld and st 00000012 | t77 poll 514 |
| `Ratatosk_ClearTargetActive` | 081F33F0 | st 00000DF0 | ratatosk-pile-driver poll 13654 |
| `FrameDisplay_GetCompactFrameIndex` | 08160380 | ld 00000000 | ratatosk-pile-driver poll 2068 |
| `Shadow_UpdateTerrain` (with ShadowTerrain_CellIndex) | 08013458 | ld 00000000-04 | t77 poll 634468 |
| `ActorSprite_InitPartDrawings` | 0811C9F8 | ld 00000044 | b29 poll 12751 |
| `Dog_LeapTowardTarget` | 080E1A28 | ld 00000000 | b29 poll 37502 |
| `SceneActorTarget_ResetContactResponse` | 0807F4B8 | ld 00000008 | b29 poll 46261 |
| `Terrain_FindBoxesById` | 0821E104 | ld 00000000, 0E, 1A | b29 poll 9045 |
| `ScrollingBackground_Initialize` | 0800266C | ld 00000000 | 1 hit |
| `SceneEffectQueue_UpdateEffects` | 08199094 | ld 00000002 | 300 hits |
| `SceneActorAnimation_SelectDirectionalEntry` | 08076034 | ld 00000008-0D | staged-registry-bat (staged) |
| `Nav_IsPositionInMesh` | 0821F204 | ld 00000004 | 1 hit |

**Potential.** None known. Each is a candidate for a closer look: a read whose result steers
game logic would make the outcome depend on the BIOS latch, which an interrupt landing at the
wrong moment can change (E3A02004 after a SWI instead of E55EC002).

### N8. `SceneActorRoute_UpdateWaitPhase` (08130E60) and `Route_GetCurrentPointNodeId` (0821E7E4): actor without a home route

* **GBA (verified, staged).** With `homeRoute.point` NULL they read `point->attributes`
  (address 6) and `point->nodeAndFacing & 255` (address 4); the ROM loads 02 (probe 0821E7E8)
  and waits two frames before advancing the route.
* **Trigger.** A Mummy created by a staged block with no home route (staged 6913).
* **Reachable.** Staged only. **Potential.** Unknown. Source:
  `notes/staged-actor-scenarios_2026-12-06.md`.

### N9. `Path_GetPointData` (0821E76C): route id past the room's routes

* **GBA (verified, staged).** A Ghost's restore handler (handler 0, via
  `Path_GetPointPositionById`) asks for route 248 (and 104) in a room with 5 routes;
  `Path_GetDefinition` returns NULL and `definition->pointOffset` reads E55E, so the point data
  is taken from 0203EC66 (`notes/port-differences-3_2026-12-06.md` section 1).
* **Reachable.** Staged only (`staged-registry-ghosts` with handler 0). **Potential.** Unknown.

### N10. `ProximityVolume_TranslateBounds` (0821FD3C): writes through a route that is not there

* **GBA (verified, staged).** `SceneActorRegistry_ResetRoute` (0807171C) passes a Crow's
  `group.route`, which a Crow does not have; the three Crows give FFFFFFFF, 003DAB64 and
  00113024. The halfword stores (`route->status = 0`, `route->mesh = 0xff`, ...) land in the
  BIOS or unmapped space and are dropped.
* **Trigger.** Target reset (handler 5) on a Crow, Pirate Island 4683.
* **Reachable.** Staged only (`staged-registry-crows`). **Potential.** None (the stores vanish).

### N11. `Otenko_EnterProjectedIdle` (081D07D8): NULL camera

* **GBA (verified, staged).** Adds `gSceneCamera->x` (read at 081D07F8); the camera panel exists
  only in the best ending's Coffin Bike scene. Elsewhere it reads the latch word and places
  Otenko far off (x 25922).
* **Reachable.** Staged only: the shipped Otenko 0xBB34 creation (procedure 6317; slot 6316) always has the panel. **Potential.** None.

### N12. `BgGfx_LoadTilemap` (08216584) and `FloorTrapPool_FindByName` (081081F0): BIOS word as a pointer

* **GBA (verified, staged).** A NULL read returns E55EC002, which these functions then use as a
  pointer; the reads at E55EC002-E55EC112 return CPU prefetch (BgGfx: 4020, 1960, 18E0, 1960,
  3701; `FloorTrapPool_IsReadyFromScript` (081082A8): 0049).
* **Reachable.** Staged only (`staged-effect-object-destroys`, `staged-scene-queries`).
  **Potential.** None.

### N13. `TutorialOtenko_BeginFadeAnimation` (081E51A4): a missing script operand

* **GBA (verified, staged).** Commands 7F67 and 7F44 (`TutorialOtenko_BeginReverseFadeAnimation`,
  081E5264) read a positional operand; without one `Script_GetPc` (0821AB18) returns 0 and
  `Script_DecodeOperand` (0821A6F0) decodes the BIOS at 00000000 (resource 32).
* **Reachable.** Staged only: shipped scripts pass the resource, and replays of seven long
  ordinary recipes decode no missing operand (`notes/port-differences-2_2026-12-06.md`
  section 3). **Potential.** None.

### N14. `PaletteTransition_UpdateChainWave` (081D3C90): six chain parts, five offsets

* **Code.** Places the six parts of the bestiary's chain display at
  `gPaletteTransitionChainOffsets[i]` from the anchor, but the table (`.data` 086126CC) has five
  `{dx, dy}` pairs, the ones `PaletteTransition_InitializeChainDisplays` uses for its five
  animations.
* **GBA (inferred).** Part 5 reads the next two bytes, 086126D6, the first entry of the chain's
  animation entry table (0): offset (0, 0), the anchor itself.
* **Trigger.** Any frame the chain wave runs. **Reachable.** Unknown: it is called through a
  handler table (`.data` near 086126xx); not measured. **Potential.** None on the GBA. A port with another data layout reads whatever
  follows the table; `#ifdef UBFIX` uses (0, 0).

### N15. `NidhoggrDuel_StartRequestedMove` (0802AAF4): the bound admits state 18

* **Code.** It rejects `requested` 0 and anything above 18, then installs
  `sNidhoggrDuelMoves[requested]`, a table of 18 entries (0-17, `.rodata`
  08604FA8). State 18 would read the word after the table, 08604FF0, the first entry of
  `sNidhoggrDuelScriptSteps` (`NidhoggrDuelScript_Hide`), and run that
  action handler as a state handler.
* **Reachable.** No: every writer of `requested` (the inline request helper and the direct
  stores in duel.c) passes a constant from 1 to 17. **Potential.** None.

### N16. `Count_StartRequestedMove` (080283BC): the Count's bound admits animation 40

* **Code.** In `src/bosses/count/Count_StartRequestedMove.c`, the unsigned byte
  check `(u8)(actionAnimation - 1) <= 39` admits values 1 through 40. The table at 08604F08
  has 40 entries, including the unused index 0. The ROM subtracts 1 for the test, then
  indexes with the original byte.
* **GBA (ROM bytes and code).** Index 40 fetches 00000000 at 08604FA8, the first word of
  the Nidhoggr duel's table. The transition updates the state and clears the previous
  callback. `SceneActors_RunStateCallback` skips a NULL callback.
* **Reachable.** Latent. `Count_InitFromScript` is the installer. Each frame resets the
  request to zero in `SceneActors_UpdateTargetMetrics` and the Count's action handlers
  request fixed animations through 39. Scene commands pick those handlers and phases
  through a fixed switch, with no script argument passed through as an animation index.
* **Potential and port.** None in shipped play. Reject 40 before accessing the table in a
  native port.

### N17. `Count_InitFromScript` (08028F78) and `Count_UpdateFrame`: two targets overlap

* **Code.** In `src/bosses/count/Count_InitFromScript.c`, keyword `-P` is the target
  count, default 1. Each iteration writes a player pointer followed by its position
  pointer at actor +0x10C, but advances by only one word. With two players, the second
  player pointer lands on the first position pointer. An empty second slot also replaces
  the first position pointer with NULL.
* **GBA (inferred from ROM loads and stores).** `Count_UpdateFrame` in its namesake C file
  reads the first position from +0x110, now either NULL or the start of a Player. When
  the second position is non-NULL, the second squared-distance write lands at +0xCC,
  overwriting the first bearing it just stored there.
* **Reachable.** Latent. The five direct Vampire placements in the shipped GCL
  specify `-P 1`. The remaining placement, ambient procedure 1680 (slot 1679), omits `-P`.
* **Potential and port.** None with shipped scripts. A port can restrict the count to one.
  Supporting more requires separate storage for each player's pointer, position and
  target metrics.
* **Related.** `NidhoggrDuel_InitFromScript` (0802BFAC) in `src/bosses/nidhoggr/duel.c`
  indexes the player and position arrays separately, but they start one word apart,
  at the same +0x10C and +0x110 offsets. With count 2, the second player overwrites
  the first position there as well. The four shipped `chara 917F` placements omit
  `-P` and therefore keep count 1.
* **Sabata.** `Sabata_InitFromScript` (0817FDE0) in
  `src/bosses/sabata/Sabata_InitFromScript.c` uses Count's one-word stride
  for two adjacent stores. `Sabata_UpdateFrame` (0817F734) in its namesake
  file reads position pointers from +0x110 and stores squared distance
  at +0xC8 and bearing at +0xCC. The second squared distance overlaps
  the first bearing. Both shipped EC71 forms in procedures 4235 and 6415
  omit `-P` and use the default count of 1.
* **Hresvelgr.** `Hresvelgr_InitFromScript` (081A2C80) likewise writes
  the player and position to adjacent words at +0x10C and +0x110 and
  advances both stores by one word per player. In its namesake C file,
  `Hresvelgr_UpdateAnimationAndTargets` (081A26D8) uses the same
  overlapping distance and bearing storage at +0xC8 and +0xCC. The
  C077 combat spawns in procedures 6409 and 12942 specify `-P 1`.
  Procedure 1681's cutscene spawn uses the default of one.

### N18. `Sabata_StartRequestedMove` (0817F444): the state bound admits index 17

* **Code.** `src/bosses/sabata/Sabata_StartRequestedMove.c` tests
  `(u8)(state - 1) > 16` before loading `table[state]`. The table has
  indices 0–16, including the unused slot zero. The guard also accepts 17.
* **GBA (ROM bytes and instruction check).** The bounds check at +0x10
  uses the decremented byte. The load at +0x1C uses the original byte.
  Index 17 reads 00000000 at 08611D14, slot zero of the following Armor
  update table. The setup records the new state and installs the NULL
  callback. `SceneActors_RunStateCallback` skips it.
* **Reachable.** Latent. `SceneActors_UpdateTargetMetrics` clears the
  requested state each frame. Sabata's combat and scripted transition
  handlers only write fixed states through 16. The scene command receiver
  selects action and choice via a switch. The script's 4EC9 command
  selects among three action phases without writing this byte.
* **Port and potential.** Reject 17 under `UBFIX` before indexing the
  table. No effect in shipped play.

### N19. `Hresvelgr_ApplyRequestedAction` (081A1EA4): the reaction table admits index 39

* **Code.** `src/bosses/hresvelgr/Hresvelgr_ApplyRequestedAction.c`
  accepts requests from 1 through 39. The table has 39 entries, with
  index 0 reserved and index 38 assigned the defeat reaction.
* **GBA (ROM instruction and data check).** The guard at +0x10 accepts
  `base.actionAnimation - 1` through 0x26. Request 39 reads 00000002
  at 08611EB8, the first word of the neighboring effect-variant table.
  The dispatch stores that value as the actor's reaction callback.
* **Reachable.** Latent. The behavior callbacks request at most 38.
  The animation cycle helper uses modulo 39. The shipped scene-message
  handler chooses reaction IDs 28–31 through fixed cases and sets up
  those callbacks directly.
* **Port and potential.** Under `UBFIX`, reject 39 before fetching a
  callback. No shipped request selects the out-of-range entry.

### N20. `Ratatosk_InitRequestedState` (081F63D0): the reaction table admits index 37

* **Code.** `src/bosses/ratatosk/Ratatosk_InitRequestedState.c` rejects a request when
  `(u8)(actionAnimation - 1) > 0x24`, so it accepts 1 through 37. `sRatatoskReactionHandlers`
  has 37 entries (0 reserved, 1 through 36).
* **GBA (ROM instruction and data check).** The guard at +0x10 is `cmp r0, #0x24; bhi`. The
  table is at 08613E14; entry 37 is the next word, 081F71D9, the first entry of the following
  table (`Ratatosk_CommandStand`, 081F71D8, in `sRatatoskScriptedStateHandlers`).
  Request 37 would install that scripted-state handler as the reaction callback.
* **Reachable.** Latent. Every writer of `actionAnimation` (+0xAA) in `src/bosses/ratatosk/`
  stores a constant from 0 to 0x13, and the debug key cycle in `Ratatosk_UpdateDebugMoveViewer`
  (081F7AA4) wraps after 36, which shows the authors' own bound.
* **Port and potential.** Reject 37 (`> 0x23`) in a port that wants the fix; nothing shipped
  sends it. Same family as N15, N16, N18, N19.

### N21. `PuzzleBlock_Update` (08005498): the break-effect table stops at type 4

* **Code.** `src/objects/puzzle_blocks.c`: an object leaving with `mode == 3` (its health ran
  out, or command 0293 stopped it) runs `sPuzzleBlockTypeCallbacks[p->type]` when that entry is
  not NULL. The table has 5 entries (break, splash, impact, NULL, NULL for types 0-4), but the
  same file creates types 5 (the limited-push block) and 6 (the palette switch):
  `PuzzleBlock_CreateFromScript` (08005B8C) picks a resource and palette for each, and
  `PuzzleBlock_CreateObject` sets `pushLimited` for 5 and starts the palette fade for 6. The
  table was not extended with the two types; nothing bounds the index.
* **GBA (ROM instruction and data check).** +0x32..+0x42 index the table at 086049B4 by the type
  byte with no compare. Entries 5 and 6 are the first rodata words of `light_fixtures.c`:
  B991F099 and 0000999B, both nonzero, so `Callback_InvokeActor` would branch to 0B991F098 or
  0000999A, neither of them code (past the 16 MB ROM in the wait-state mirror; past the 16 KB
  BIOS). Not run.
* **Reachable.** No (inferred from the scripts). Shipped `command E02A` creations (procedures
  1060 and 4943, through 1059, 1061, 1062, 4941, 5236) use types 0, 1, 2, 4 and 6, never 5.
  The type-6 switches (procedures 1062 and 4943) all have `-l 9999`; `PuzzleBlock_ApplyTerrainInteraction`
  damages only types 0-2, and the four `command 0293` stops target ids 0xEEC, 0xEED, 0x4EFC and
  0x4EFD, all type 0 (procedures 3953, 4211). So no type 5 or 6 object reaches mode 3.
* **Port and potential.** A port can treat types 5 and 6 as NULL entries (no effect), which is
  what the NULLs for 3 and 4 suggest. Same family as N15-N20.

### N22. `SceneActorBehavior_IsNearParticipant` (08078078): the player loop runs to `gPlayerCount` inclusive

* **Code.** `src/scene/actor/behavior/SceneActorBehavior_IsNearParticipant.c` tests whether a
  monster is within 255 units (x and z) of any player, then of the kind-4 contact node. The loop
  is `for (i = 0; i <= gPlayerCount; i++)` over `gPlayers[4]`, one more pass than there are
  players; the other loop over the player count (`SceneActorRegistry_TestNearestPlayerBounds`)
  uses `<`, and most player loops use `i < 4`.
* **GBA (ROM instruction check).** +0x0A..+0x10: `ldrh` of `gPlayerCount` (02000544), `cmp r6, r0`,
  `bgt` to the exit, so the body runs for i = count. With four players it loads 02000590 as
  `gPlayers[4]`: `gPlayerEffectPendingCount` and the halfword after it, read as a `struct Player *`;
  zero is skipped by the NULL test, anything else is dereferenced at +0x30/+0x34 (low memory).
* **Reachable.** In one-player play the extra pass reads `gPlayers[1]`, inside the array and NULL
  (measured: bank 0022 in scene 3611, `gPlayerCount` 1, 02000584..0200058C and 02000590 all 0), so
  nothing happens. Callers are `SceneActorBehavior_UpdateColliders` (08078700, `bl` at 08078802)
  and `ActorContact_UpdateColliderPositions` (080989FC, `bl` at 08098A20). **The out-of-range read
  is unreachable (inferred from code and script data, bugs12).** The count is raised only by
  `Player_InitializeFromScript` (via `Player_Create`, `chara F5EB`) and `Player_OnCreate` (via
  `LinkPlayer_CreateTask`, which has no `bl` or data reference in the ROM), and the slot is the
  spawn's `-i`. The 15 shipped `chara F5EB` spawns pass `-i 0` (procedures 904, 1003: Django)
  or `-i 1` (1682, 3835, 6549, 6587, 6615: the kind-6 partner), and the two-spawn procedures pick
  one in exclusive branches, so the count reaches 2 at most and the extra pass reads `gPlayers[2]`,
  still NULL. Four players never exist.
* **Port and potential.** None known. A bounds-checked port should stop at `gPlayerCount - 1`
  (identical results whenever `gPlayers[count]` is NULL, as in all observed play).

### N23. `SceneCharacter_OnStateChange` (081CC610) and three more: the state bound admits the table's length

* **Code.** Four NPC state hooks install `table[nextState]` as the state callback when
  `nextState >= 1 && nextState <= N`, with N equal to the table's entry count:
  `SceneCharacter_OnStateChange` (`<= 0x60`, `gSceneCharacterStateEntries`, 96 entries),
  `Otenko_OnStateChange` (081CFFAC, `<= 0x22`, 34), `Kuro_EnterRequestedState` (081D2544,
  `<= 24`, 24) and `StoryCharacter_EnterPendingState` (081C6710, `<= 14`, 14). One template, the
  same slip as N15-N20.
* **GBA (ROM layout, checked again by bugs16).** The bounds are `(n - 1) <= 0x5F / 0x21 / 0x17 /
  0xD` in the ROM. Index N reads the word after each table, and each of those words is the first
  entry of a separate table that another function loads by its own literal (08612344,
  086125F0, 086126BC): `SceneCharacter_UpdateIdleState` for the scene characters and Otenko,
  081D374D (`PlayerParticleCloud_ShutdownModule`, an empty function) for Kuro, and
  `gSceneCharacterStateEntries[0]` (NULL, which the update NULL-checks) for the story character.
* **Reachable.** No, from the code only: every writer of `nextState` found passes a constant inside
  the table (highest: 0x5F, 0x21, 0x17, 13). Not measured.
* **Fix.** `#ifdef UBFIX`: `nextState < N`.

### N24. `Otenko_UpdateTransitionFade` (081CF264): the effect is tested before it exists and after it is freed

* **Code.** The state creates its transition effect at tick 30 and, whenever the animation
  callback does not return 1, calls `Otenko_IsTransitionEffectFinished(effect->transition)` and
  then destroys it and sets `done`. Nothing clears `transition` after the destroy, and
  `Actor_Allocate` zeroes the actor (`Memory_Clear`), so before tick 30 on the first entry it
  reads through NULL (BIOS words), and on any later entry, or on the frame after `done`, it reads
  and kills a task that was already killed and freed (`Task_Kill` sets a flag at +0x12 of
  whatever now occupies that memory).
* **Reachable.** No, from the code only: the state is selected only by Otenko command 10, which no
  shipped script sends (command list in `notes/staged-frontier-5_2026-12-06.md`); the ledger
  reaches it only in two staged recipes. Not measured.
* **Fix.** `#ifdef UBFIX`: test `effect->transition` first and set it to NULL after the destroy.

## Calls through bad pointers

### C1. `SceneActorRegistry_SetMovementMode` (08070070): movement setters on a Bat

* **Code.** Commands 60FB (`SceneActorRegistry_SetScriptActorMovementMode`, 08070A40) and 4E22
  (`SceneActorRegistry_SetMovementModesFromScript`, 08070A90) set a movement mode; mode 1 puts a
  Bat into chase state 12, and its callback table has no entry 12.
  `SceneActorState_DispatchActionOrYield` (08131B40) then calls
  `Callback_InvokeActor` (0824923C) with the value past the table.
* **GBA (verified in mGBA).** `bx` to 0000000C (mode 1) or 00000004 (mode 0): the CPU runs the
  BIOS vectors in ARM state, the HLE BIOS returns into garbage, reaches the reset vector and
  jumps to 08000000. `AgbMain` is entered 15,378 times in 600 frames and the game never polls
  input again (a reboot loop). A real BIOS runs its own abort handler; not measured, but the
  game state is lost either way.
* **Trigger.** Staged block at poll 2449 of bank 0019's saved room
  (`tools/portcov/tests/bat_movement_crash.json`).
* **Reachable.** Staged only. The GCL decoder walked all 5,615 populated procedure slots,
  including nested blocks. Every `command` and `chara` registry key was a constant.
  Neither 60FB nor 4E22 occurred as a registry key or a direct command.
* **Potential.** A reset or freeze from the staged call. A port should reject movement
  modes the actor's callback table cannot serve.

## Buffer overflows

### O1. `ScriptPrompt_ResetDisplay` (081E0818): unbounded copy into a 32-byte stack buffer

* **Code.** Copies the prompt's `-t` title text into `u8 text[32]` on the stack with
  `while (*src)`, after a 2-byte prefix and before a 2-byte suffix: a title longer than 27 bytes
  overwrites the stack frame (28 or more leave no terminator; more than 28 write past `text`).
* **GBA (verified, staged).** With the long text 9969 as title and the description shown (`-p 1`)
  the ROM returns to 7802BE02 (`Jumped to invalid address`) and never reaches the scheduler.
* **Reachable.** No: no shipped script creates the prompt (A67B, `ScriptPrompt_Create`, and its
  settings CC8D have no caller in the script image). Source:
  `notes/staged-frontier-4_2026-12-06.md` "Findings".
* **Potential.** None in shipped play. In principle a controlled title overwrites the saved
  return address (code execution), but no way to choose the title from play is known.

## Arithmetic

### A1. `ActorController_UpdateDecayingVelocity` (0818351C): shift by 32 or more

* **Code.** `20 >> (actionCounter >> 1)`; from `actionCounter` 64 the shift count is 32 or more,
  undefined in C.
* **GBA (verified).** Register shifts use the count's low byte; 32-255 give 0 for `asr` of a
  positive value. Probe at 0818353A: count 0x20, result 0, so the velocity ends at 0 as intended.
* **Reachable.** Yes: Cloud Armor's second loop (kind 5) and the Black Knight (kind 11), through
  `Armor_UpdateFacingActionSequence`. Measured on `staged-armor-t5-cloud` and `-t11-knight`.
* **Potential.** None on the GBA. Any engine that masks the count to 5 bits (x86, wasm) moves the
  Armor 20 units per frame instead: a desync source for ports and some emulators' recompilers.
  Source: `notes/port-differences-4_2026-12-06.md` section 1 (branch `claude/wk-diff4`).

### A2. `Kuro_UpdateJumpToTarget` (081D1E78): BIOS `Div` by zero

* **Code.** `duration = round(Sqrt(-200 * (target.y - start.y)) / 10)`, then
  `Div(ticks * dx, duration)` each update. A target at Kuro's own height gives duration 0.
* **GBA.** mGBA's HLE `Div` returns the numerator's sign (1 for 0/0) and Kuro ends at x/z
  1377/1025 from 1376/1024 (verified in mGBA). The real BIOS loops forever when the numerator's
  absolute value exceeds 1 (GBATEK), so on a console the game would freeze once `ticks * dx` exceeds 1
  in absolute value, the second update when Kuro moves sideways (inferred, not measured). A target above Kuro makes the `Sqrt`
  argument wrap to a huge value: a very long jump (inferred).
* **Trigger.** Command 42 (state 22) with target y equal to Kuro's y
  (`tools/portcov/tests/kuro_level_jump.json`, branch `claude/wk-diff4`).
* **Reachable.** Staged only: no shipped script sends command 42. **Potential.** None in shipped play.

## Uninitialized data

### I1. Struct padding copied from the stack

* **Code.** `Sword_InitAttackComponents` (080F6F90), `Otenko_CreateFromScript` (081D0C04) and
  `Mummy_InitCollision` (080D7EA0) fill a 3-halfword position or offset in a 4-halfword local
  struct and copy the whole struct into the object; the fourth halfword is never written.
* **GBA (verified).** Stack leftovers land in the object: Sword task + 0x1E2 / 0x1EA (0200,
  6108), Otenko + 0x6E, + 0x11E, + 0x242 (FFFF), Mummy `colliderB.offset.pad` (0200).
* **Where the value comes from (verified).** Not an allocator fill: the local's previous stack
  contents. `Otenko_CreateFromScript` writes `z` with a bit-field read-modify-write of the word
  that holds `z` and the pad (081D0C64-081D0C6C: `ldr r1, [sp, #12]`, insert, `str`), so the
  pad keeps the high half of whatever an earlier call left in that stack word. In
  `tools/portcov/tests/otenko_projected_bank0000.json` (poll 1519) the slot is 03007B36, the
  word stored is 03000400, and Otenko + 0x6E..0x6F read 0300 at poll 1521 (an earlier run of the
  same scene measured FFFF): the value depends on what ran before in that frame. The port's
  wasm stack slot holds 0000. Harness `watch 3007b34:4` from poll 1
  (`staged_diff.mjs --rom-at`, notes/port-differences-5_2026-12-06.md).
* **Also `AnimSprite_InitLinked` (0821983C).** With no position it zeroes `x`, `y` and `z` of its
  local `struct ContactPosition` but not `pad`, and `AnimSprite_InitAtPosition` (082197A4) copies all
  eight bytes into the sprite (082197EC-082197F2: two `ldr`, two `str`). In `solar-sensor-midroom`
  the word at 02009380 (the sprite's `z` and `pad`) is written 00000000 by 082197F2 on the ROM
  (harness `watch 2009380:4`, frame 2596) and holds 088B0000 on the port from poll 2207: the port's
  stack slot held 088B. Found by `tools/portcov/ram_close.mjs` (notes/port-differences-8_2026-12-07.md
  section 4), which shows the same high halfwords (08DD, 08DE, 08DF, 088B) and pointer high bytes
  (02) differing at regular strides through the allocator's heap at the closing poll of the three
  recipes sampled (`solar-sensor-midroom`, `bank0002-prison-crate`, `bank0029-axe-contact`): copies of uninitialized
  stack bytes.
* **Reachable.** Yes, at every creation. **Potential.** None: no reader of those halfwords was
  found, and patching them on the port changed nothing downstream.

### I2. `CountAi_Dash` (08023FE8): grab-box heights are uninitialized

* **Code.** In `src/bosses/count/count_controller.c`, the Count's grab scan
  initializes only the x and z of its local `min` and `max` bounds. The inlined
  `ProbeAdd` also reads and adds their y components.
* **GBA (ROM instructions).** The loads at 080240BE and 080240EC read the uninitialized
  height halfwords. The sums stay in the stack boxes. Their only consumer,
  `Count_FindPlayerInBox` (08022624), compares x and z at offsets 0 and 4.
* **Reachable (inferred).** Entry 3 of the Count's primary-action table runs the scan,
  and the branch needs `particleFlag == 1`. The reaction picker sets that flag when
  a kind other than 3 selects step value 2 at half health or lower. The kind-0 step
  table supplies 2, and shipped kind-0 fights can pass half health. Existing
  `auto/pilot-lifeless-town-count` coverage records the scan function. The specific
  stack loads were checked in disassembly, without a branch-level replay measurement.
* **Potential and port.** None on the GBA. Initialize both y components before the
  addition in a native port, or add only the x and z components the test uses.

### I3. `Dog_UpdateCollisionBounds` (080DEA7C): a wide attack box inherits its height from the stack

* **Code.** In `src/monsters/dog.c`, the Dog fills horizontal extents for
  its wide and narrow attack boxes. The vertical extent of 100 is
  assigned only to the narrow box. The wide branch copies its entire box
  to the forward attack collider.
* **GBA (ROM instruction check).** The wide branch loads the word at
  `sp+8` at 080DED02 and stores it to the collider extent at 080DED14.
  The X-coordinate stores preserve the upper halfword, which is the
  vertical extent at `sp+0xA`. The ROM makes no assignment to that
  halfword. Collision processing uses the signed vertical extent in its
  overlap test. The stack value and its hit outcome have not been measured.
* **Reachable.** `Dog_UpdateTrailAttack` sets the wide-box flag. On each
  update, `Dog_FinishFrame` rebuilds the bounds. The trail attack schedules
  `SceneActorAnimation_RefreshTimedAttackCollider`, which refreshes the
  wide collider on animation ticks 13 through 23. The ordinary
  `white-forest-axe-defeat` replay covers both trail controls.
* **Port and potential.** The vertical extent can affect whether the trail
  attack connects. A faithful native implementation should supply the
  inherited GBA value explicitly under `UBFIX` once the relevant stack
  states have been measured. No exploit is known.

### I4. `ActorPhase_UpdateTimedFlicker` (080F7868) and `ActorPhase_UpdateReverseFlicker` (080F815C): Axe flicker reads an unset local flag

* **Code.** In `src/monsters/axe/axe_contact.c` and
  `src/monsters/axe/actor_phase.c`, each update passes the address of
  an uninitialized local flag word to a flicker timer. On a toggle
  frame the timer reads and inverts bit zero. On other frames it usually
  leaves the word untouched. The caller uses the bit to choose the
  auxiliary sprite's black or effect palette.
* **GBA (ROM instruction check).** The forward and reverse calls at
  080F78E0 and 080F81A6 pass the local at sp without writing it. At
  frame zero the forward helper's modulo test is zero, so the helper
  loads the unset word at 080FC4C0 before writing the toggle. The initial
  stack bit has not been measured.
* **Reachable.** The normal `pilot-axe-3998-fight` replay reaches the
  forward control and its timer. `SceneActor_AdvanceOffsetApproach`
  installs the forward control with elapsed frame zero. The reverse
  controller is also installed by Axe attack exits, though its execution
  was not verified in a normal replay.
* **Port and potential.** This can affect the palette shown on individual
  frames. A faithful native implementation should use `UBFIX` to
  supply the measured GBA bit rather than read an uninitialized host
  local. No exploit is known.

### I5. `VanargandHead_InitFromScript` (081F1C2C): the registered body copies unset stack coordinates

* **Code.** `src/bosses/vanargand/VanargandHead_InitFromScript.c`
  passes an uninitialized local vector to `SceneActors_Initialize`.
  The body initializer copies it into the registered body. The head's
  scrolling position and the scripted `-w` position are separate fields.
  The per-frame target metrics read X and Z from the registered body.
* **GBA (verified).** The ROM supplies `sp + 4` at +0x116 without
  writing the eight-byte vector. In the stock save-0071 chase,
  `SceneBody_Init` (08225AB4) had words 0200CC64 and 00000630 at its
  position write on harness frame 2687. The resulting body retained
  `(-13212, 512, 1584)` in scene 6322. With a zero target position,
  the end-of-replay RAM dump held squared distance 177066000.
* **Reachable.** `VanargandHead_Create` starts this initializer during
  the ordinary head chase. The replay measured the copied words and
  the target metric. It did not establish a change to the chase outcome.
* **Port and potential.** Preserve the inherited values for ROM replay
  fidelity. A native `UBFIX` path needs defined coordinates for this
  vector. The intended initial position for the generic body is unknown.

### I6. `DamageController_Update` (0800C878): the hit and defeat scripts get an unbuilt argument descriptor

* **Code.** `src/objects/hazards/damage_controller.c`: when accumulated damage arrives, the update
  copies the last hit position into `values[3]` and calls `Script_Call` (0821AD08) with `deathArgs` or `hitArgs`, two uninitialized
  `struct ScriptUtilityArguments` locals. Nothing sets their `count` or points `values` at the
  array, as every other `Script_Call` caller does (`Statue_RecordDefeat`, 08203660, for one).
* **GBA (ROM instruction check).** At +0x5C..+0x70 the three coordinates go to sp, sp+4, sp+8;
  +0x74 passes sp+0xC, which no instruction in the function writes. The procedure receives
  whatever count and pointer the stack held, and never the hit position.
* **Reachable.** No. The Damage Controller is actor 55C2 (`DamageController_Create`, 0800CB60);
  no `chara`/`command` 0x55C2 appears in `gcx.py dis`, and the coverage notes list it as staged
  only (`notes/staged-frontier_2026-12-06.md`).
* **Port and potential.** Unknown in a staged block (garbage arguments; not measured).
  A port builds `{3, values}` under `UBFIX` if it wants the evident intent; the matching unit is
  unchanged.

### I7. `SceneActorAttachment_SelectOffsets` (0807C644): the Spider's emote bubble gets unset offsets

* **Code.** `src/scene/actor/attachment/SceneActorAttachment_SelectOffsets.c` switches on the
  monster category and writes the bubble's height and depth offsets only for categories 1, 3, 4,
  5-8, 10, 0x15, 0x17 and 0x19 (Mummy, Golem, Ghoul, Skeletons, Mimic, Dog, Ghost, Vorn); there is no
  default. Its caller `SceneActorAttachment_ReplaceResponseSlot` (0807C72C) declares `y` and `z`
  without a value and passes them to `ActorAttachment_CreateSpriteSlot` (kind 0) or
  `ActorAttachment_CreateValueSpriteSlot` (kind 1), which store them as the slot's position offset;
  kinds 2 and 3 use `z` the same way.
* **GBA (ROM instruction check).** `y` and `z` are sp+0x1C and sp+0x20 (+0xDE/+0xD8 and
  +0x1B8/+0x1B2 pass their addresses); no instruction of the function stores to them. For an
  unlisted category the bubble gets whatever an earlier call left in those stack words.
* **Who reaches it.** Only the Spider. `SceneActorReaction_UpdateRouteRecovery` (kind 0, event 2,
  once `counter2AC` passes 60: the "gave up the chase" bubble) is behavior 9 of the Spider
  (`spider.c`, category 2), the Slime (`slime.c`, 0x16) and the centipede body
  (`CentipedeBody_InitBehaviorTable`, Tentacle category 9). Behavior 9 is entered only through
  `SceneActorReaction_BeginTargetRecovery` (0812EED8 schedules it with
  `SceneActorDelay_Prepare(..., 9, 30)`), the Vorn's copy of it, and the Axe's own
  `EnterState(actor, 0, 2, 9)`. The Spider installs `SceneActorReaction_BeginTargetRecovery` in
  `Spider_Init` (080A4AFC); the Slime and the Tentacle do not, and no other store of 9 to their
  behavior exists (their writers store 0, 1, 2, 4-8 or 0xF, or restore a behavior saved from the
  actor itself), so their table entries are dead (inferred from the C).
  The Slime's entry 5 (`SceneActorRoute_UpdateContactRecovery`, which also sends event 2) is dead the
  same way. The authors did leave the Spider out of the bubble elsewhere:
  `SceneActor_UpdateStatus` (its recover-and-release path) skips categories 2 and 0x19 before
  sending event 2, so the missing case reads as an oversight in the recovery path, not a design. The
  sound side (`SceneActorEffect_PlayCategorySound`) has no case for the Spider either (harmless).
* **Measured (staged).** `bank0002-skeleton-encounter` (checkpoint 0002) spawns two Spiders at frame
  21863 (probe on `Spider_Init`); in that replay they never enter behavior 9 and never send any
  bubble. With the Spider at 0200E3A4 forced to behavior 9 and `counter2AC` 100 by a RAM poke at
  tick 23000 (its natural call chain otherwise: Spider update, behavior dispatch,
  `SceneActorReaction_UpdateRouteRecovery`), a probe at `SceneActorAttachment_ReplaceResponseSlot`
  +0x10E (the loads of the two locals for `ActorAttachment_CreateSpriteSlot`) read y = 0xAC and
  z = 0x080A4689, a return address into `SceneActorPlacement_BeginNearbyPlayerContact`; the other
  Spider in a second run read y = 0x60, same z. The slot is created (0x02010680). With the category
  byte (+0x98) poked to 4 for the same frame the probe reads the Ghoul's 0x190 and 0x140. The
  listed categories in ordinary replays: the `pilot-axe-3998-fight`, `pilot-white-forest-ghoul` and
  `pilot-dark-castle-paradise-circle` replays call it with categories 1, 4, 5, 0x15 and 0x19 only.
* **Second path (inferred, bugs14).** `SceneActorReaction_SettleDisplacement` (0808170C) sends kind 3
  (the three-part "dizzy" slot, which uses `z`) with the actor's category, and every chase family's
  init installs it in its reaction table: the literal 0808170D is in `Spider_Init`, `Octopus_Init`,
  `Ivy_Init` and `Axe_Init` (categories 2, 14, 0x18, 12/13, none listed) as well as the listed
  families. Its sound switch has no case for them either. The coverage ledger has this function only
  in `pilot-continuous`, `t77` and staged registry recipes for listed families; what triggers it and
  whether those four reach it was not established. The next handler in the same tables,
  `SceneActorReaction_TryResumeRoute` (08082184, literal 08082185 in the same eleven inits), sends
  the kind 0, event 2 bubble with the category after 60 frames; the ledger has it only in
  `pilot-white-forest-vorn-dark-fang` (Vorn), `staged-registry-vorn`, `pilot-continuous` and `t77`. `SceneActorReaction_SinkAndRemove` skips the
  bubble for categories 2 and 22, another sign the authors knew those two have no offsets.
* **Reachable.** Spider: unknown. The entry function `SceneActorReaction_BeginTargetRecovery` runs
  in ordinary play for a Dog (`pilot-dark-castle-paradise-circle`, frame 5553), which then spends 7
  frames in behavior 9 and resumes the chase before the bubble; no replay with a Spider losing its
  target was found. Slime and Tentacle: no.
* **Port and potential.** Cosmetic on the GBA (the bubble's stored offset is a code address; where
  it is drawn was not established). A port can zero `y` and `z` under `UBFIX`; the matching unit is
  unchanged.

## Dead code and unreachable states

### D1. `BatFlock_CreateTask` (080111A8): the bat flock is never created

Command E534 creates a flock of bats with its own movement states. No shipped script contains
E534, and even a created flock could not be commanded: `BatFlockBats_DispatchCommands`
(0801037C) handles kind-10 scene messages of types 0, 1, 2 and 11, while the 122 kind-10
messages in the shipped event scripts use types 6-13 except 11, and no C code sends kind 10.
So `BatFlockBats_StartStraightAdvance`, `BatFlockBats_StartLaunch`, `BatFlockBats_StartConvergence`
and `BatFlockBats_StartActorChase` cannot run. Cut content, likely. They do work when staged:
`auto/staged-bat-flock-commands` sends the four types as kind-10 messages through DDD0 and both
engines run every flock state. Sources:
`notes/staged-frontier_2026-12-06.md`, `notes/staged-frontier-2_2026-12-06.md`.

### D2. `TextSequence_OnDestroy` (081D7290): unreachable phase

It is entry 4 of the text sequence's phase table, but `TextSequence_SetState` (081D70C4) is only
ever called with 0-3, and the task's destroy callback is `TextSequence_ReturnZero`.

### D3. 750 functions that nothing calls

No `bl`, no pointer word and no C caller anywhere in the ROM: 28 library units (libgcc 17,
m4a 11), 16 link/serial library pieces, and about 700 pieces of game code (getters such as
`Solar_IsEnabled` and `SunClock_GetSunriseHour`, four ScriptActor commands missing from every
command table, unused singleton resets). Probably debug-only callers compiled out.
`notes/staged-frontier-4_2026-12-06.md` "The never-called class".

### D4. `LinearMote_Create` (0812D7D0): the linear-mote particle pool is never used

A complete effect pool that nothing outside itself reaches: `LinearMote_CreateDefaultMode`
(0812D7A8) and `LinearMote_CreateWithMode` (0812D7BC) are its only entry points and have no
`bl` and no pointer word anywhere in the ROM (they are two of the 750 in D3). Below them,
`LinearMote_Create` allocates through `ParticleEffectPool_GetOrCreate` (0812D9D4), which
creates the pool task (`ParticleEffectPool_Init`, update `ParticleEffectPool_Update`, destroy
`ParticleEffectPool_DestroyTask`), and `SceneMovingParticle_AllocateEntry` (0812D670). The
pool's slot callbacks `ScriptedColliderPool_RunIdleHook` (0812D66C), `LinearMote_UpdateMotion`
(0812D704, which calls `LinearMote_UpdateAlternatingFrame`) and `LinearMote_Remove`
(0812D758) are held only in the three-word table at 08610808, which only
`ParticleEffectPool_Update` loads. Twelve functions in all, none run in shipped play.
**Verified** by `tools/portcov/dead_code.py` (every branch, code address load and four-byte
pointer word at any byte offset in the ROM that names a group function or the table lies inside
the group), which the coverage ledger reruns on every rebuild. The port's testbench enters eight
of them by direct calls; the ledger counts the twelve as never called.
Source: `notes/staged-frontier-8_2026-12-06.md`.

### D5. `Clock_CheckRtcDate` (082290F4): the RTC retry loop never retries

At boot `Clock_CheckRtcDate` calls `Clock_CheckRtcStatus` (08229440) up to five times, waiting
`Clock_WaitCycles(200)` (082284CC) after each -1. `Clock_CheckRtcStatus` returns -1 only when
the low nibble of `Rtc_CheckAndReset` (082489A0) is not 1, and that happens only when
`Rtc_ReadStatus` (08248AFC) or the second `Rtc_Reset` (08248A78) returns 0. Both return 0 only
when the driver's software lock `gRtcProtected` is already 1, never because of anything the chip
answers: no SIIRTC routine reads an acknowledge bit. `Clock_BeginRtcAccess` has just run
`Rtc_Initialize`, which clears the lock, and nothing else holds it at that point of `AgbMain`
(an interrupt that takes the lock finishes before the main thread resumes). So the first call
always returns 1 and `Clock_WaitCycles` never runs. The two other retry loops that call it,
`Clock_ReadValidatedRtcDateTime` (08229258) and `Clock_WriteDateTime` (08229180), are dead the same
way and more plainly: each sets `REG_IME = 0` and runs `Clock_BeginRtcAccess` (so `Rtc_Initialize`
clears the lock) right before `Rtc_ReadDateTime` or `Rtc_WriteDateTime`, which return 0 only when
that lock is held, so their first try returns 1 too. `tools/portcov/dead_code.py` group "RTC retry
wait" checks on every ledger build that these three call sites are the only references to the
function, and the frontier counts it as never called. A missing or faulty chip goes the other way:
every byte reads FF (absent), which the date check rejects, and the game falls back to
2005-07-28 12:00 with `gSunClock.pad9` = 1. `Clock_CheckRtcStatus` also tests the power-failure
bit and returns 1 on both branches, so a power failure is not reported either.
**Verified** for the fault responses: `auto/lane9-rtc-fault-power-fail` (status 80),
`auto/lane9-rtc-fault-twelve-hour` (status 00) and `auto/lane9-rtc-fault-absent` (no chip) run
`Rtc_Reset` and `Rtc_WriteStatus` on both engines with agreement, and none enters
`Clock_WaitCycles`. The lock argument is **inferred** from the code. Source:
`notes/port-differences-6_2026-12-06.md`.

### D6. `Armor_UpdateAlignedStrikeDecision` (08189D04): three Armor kinds nothing creates

The Armor (`Armor_Create`, registry key E043) picks its decision function from the 16-entry
kind table at 0824F0CC by the kind byte `+0xB38`, which `Armor_InitFromScript` reads from
script keyword `t` and nothing writes afterwards. The thirteen script procedures that spawn an
Armor (1628 to 1639 and 7698; `tools/assets/actors.py`) pass the constant kinds 0 to 9, 11, 12
and 13 only, so kind 10 (`Armor_UpdateAlignedStrikeDecision`), kind 14
(`Armor_UpdatePrimaryBehaviorByInverseFlag`, 08189CAC) and kind 15
(`Armor_UpdateSecondaryBehaviorByInverseFlag`, 08189CD8) never run, along with the kind-10,
14 and 15 branches elsewhere (`Armor_ReceiveColliderContact`'s element table,
`Armor_InitParts`, the kind-14 white fade in `Armor_UpdateTimedAttackMode`). Kinds 3, 5, 7, 9
and 13 are the odd-loop variants (`proc_7699`: `gs[0x59e]` odd and `gs[0x5ac] != 8`), so they
are reachable. **Inferred** from the script image and the C; not a reviewed dead-code group
because the three functions are live entries of a table whose other entries run.
Source: `notes/near-a-save_2026-12-06.md`.

### D7. `StatusPanel_BeginAccountSelection` (0816A578): an account quantity panel nothing opens

`StatusPanel_BeginAccountSelection` has no `bl`, no code address load and no pointer word at
any byte offset in the ROM. Below it sit a quantity selector with a projected balance
(`PauseMenu_UpdateQuantityInput` 0816A280, `StatusPanel_DrawProjectedBalance`,
`PauseMenu_RefreshPriceDigits`, `StatusPanel_UpdateGaugePosition`), a detail view
(`StatusPanel_BeginDetail`, `MenuPrompt_UpdateDetail`) and a prompt with a delayed choice
(`MenuPrompt_RampDisplay`, `MenuPrompt_UpdateChoice`, `MenuPrompt_FadeChoice`,
`MenuPrompt_FinishDelayedChoice`, `Hud_UpdateFirstPostScriptWait`); every reference to any of
the 16 comes from inside the 16. The live account panel of the valuables page (valuable 39,
`Hud_BeginRetryPanel`, `DarkLoan_OpenDisplay`) does not use them. Probably an earlier deposit
or loan amount entry, replaced. **Verified** by `tools/portcov/dead_code.py` group "status panel
account selection" on every ledger build. Source: `notes/staged-frontier-10_2026-12-07.md`.

### D8. `SceneHud_DispatchSelectedAction` (0816FB0C): item action kinds 10-14 never occur

Using an item from the pause item or valuables page dispatches on the item definition's action
kind (`gItemActionDefinitions[id].actionKind`, the u16 at +2 of a 16-byte row): kind 10
`PauseMenu_BeginVitalRatioExchange`, kind 11 `PauseDisplay_BeginRandomTransition`, kind 13
`PauseMenu_BeginTypeThirteenItemUse`, kind 14 `PauseMenu_BeginTypeFourteenItemUse`. The applied
effect then runs from the table at 08611BF0 (one word per kind, indexed by
`PauseMenu_ApplyItemSlot` from that base): entry 10 `PlayerStatusPanel_RestoreStats`, entry 12
`PauseMenu_RequestSecondaryEffectMode`, 13 `PauseMenu_ClearItemSlotValues`, 14
`PauseMenu_ClearEquippedItemState`. `SceneHud_FinishPageExit` creates the Health burst effect
(`HealthBurstEffect_Create` and 17 more) only when `+0x487C` is set, and the only nonzero store to
it is `PauseMenu_RequestSecondaryEffectMode` (a scan of every literal 0x487C in the code).
No item has these kinds. Rows 0-54 (the 55 named items) use kinds 0-5, 7, 8, 9 and 16 only;
the first row at or past 0 whose kind is 10-14 is row 317, past the end of the table. And no
id of 55 or more reaches a bag: the consumable bag (`GameState +0xA0`) is written only by
`Inventory_SetItemId` (callers: `Inventory_AddItemWithState` for ids up to 0x26 from
`Inventory_AddItem`, the shop purchase from the byte catalogs at 0824DF6C and the scripts'
merchant lists 10, 16, 18, 23, 24, the ice-pop roll 30/31 and the aging replacements 2, 5, 14,
30/31) and by the swap; the valuables bag (`+0x838`) only by `Inventory_SetKeyItemId` from
`Inventory_AddKeyItem` (ids over 0x26 from `Inventory_AddItem`), clears and swaps.
`Inventory_AddItem`'s ids come from the Vector Coffin return (43), the script command 305A and
the reset 71C6: the script image passes constants 1-43, chest and drop tables whose item entries
are at most 52 (`text#210`, `text#211`, `text#9941`-`9948`, `text#1568`, the random tables
`text#5450`-`5454` and `text#9834`-`9837`), the bike points exchange lists (procedures 2195-2197:
0, 4, 12, 27-29, 36-38) and byte-sized fields (enemy drops masked with `& 255`, `t2` variables),
none of which can reach 317. Sources the first version of this proof left out (independent
audit, `notes/audit_2026-12-07.md`; each bound rechecked from the C and from `gclview` output,
`notes/audit-fixes_2026-12-07.md`): `Inventory_AgeItems` (0822D2E0) writes the constants 7, 8
and 21 straight into the consumable bag when a spoiling item 6 changes its grid neighbors (its
other replacements come from `Inventory_GetAgedItemReplacement`, 0822D248: 2, 5, 14, the ice-pop
stick 30/31 or -1); the enemy drop procedure 1139 passes `data(5455)` (6 byte pairs category,
item: items 1, 13, 19, 22, 20, 25) and `data(5456)` (4 pairs: items 0, 12, 15, 17) to proc 1143,
which reads them with `ScriptUtility_ReadIndexed` size 0 (one byte) at
`(Random(count << 4) >> 4) % count` with count 6 and 4, the tables' own lengths: at most 25;
proc 2535 (the Doronbo prize) writes one of two 14-value lists (2, 5, 8, 14, 30, 36, 37, 38, 4,
5, 18, 20, 32, 42 or 2, 5, 8, 14, 30, 27, 28, 29, 2, 3, 12, 13, 19, 31) and picks index
`Random(14)`: at most 42; proc 6384 (the rank trial reward, with 6382 and 6383) holds four
5-value lists (24, 6, 7, 8, 21; 35, 0, 12, 4, 4; 45, 27, 28, 29, 29; 8, 36, 38, 37, 37) indexed
by proc 6382's result, 0 or 1 + `Random(4)` (Bronze) / 1 + `Random(3)`: at most 45; the password
New Game procedure 546 adds the constants 37, 19, 22, 25, 4, 36 and 1; and the script VM's own
GameState accesses (`gs[...]` in `gclview`) are all at constant offsets, none of them a write
inside `+0xA0`-`+0xBF` or `+0x838`-`+0x857`: the only bag access is proc 907's
`Script_SaveVariables(gs[0xa0][arg1])` for slots 0-15, a read that snapshots the bag, and the two
indexed accesses past `+0x800` are reads compared with 0. So the four dispatch cases, the four table entries and everything
only they reach (38 functions) never run. Kind 6 is unused as well but shares its code with
kind 7. The kinds look like effects designed for items that were cut. **Verified** for the code
references by `tools/portcov/dead_code.py` group "item action kinds 10-14" (the four dispatch
calls and the one Health burst call are the only references from outside the group, and only the
table words for entries 10 and 12-14 name its functions); the item-id bound is **inferred** from
the script image and the data above. Source: `notes/staged-frontier-10_2026-12-07.md`.

### D9. `SpreadShot_Create` (08125928) and 956 more: functions no reference chain reaches

D3 counted functions with no caller; this extends it to everything only dead code reaches.
`tools/portcov/reach.py` builds a reference graph from the ROM: every `b`/`bl` and code address
load in `gen/code.s` (with the RFU interrupt functions decoded as the ARM code they are), every
Thumb `add rN, pc` (and the ARM code an `add`/`bx` veneer enters), every four-byte word at any byte
offset equal to a function start (with or without the Thumb bit), every aligned word that points
into a body, every word of the decompressed LZ77 archive entries, and a fallthrough edge from any
body whose last instruction can continue. Its roots are the cartridge entry, the code copied
to IWRAM at boot, and every function that a data word outside the code points at. A function no
root reaches never runs. Two refinements, each a fact about agbcc output: an unaligned window
inside a C function's body is instruction bytes (a literal load reads aligned words only), and a
data word pointing into the middle of a C function is no entry (agbcc emits one entry per
function and keeps its jump tables in the body); both are counted for library and INCLUDE_ASM
code. A word wholly inside a PCM sample body or a terrain LZ77 stream is not a reference (the
resource rule, see D12), unless an aligned word anywhere else in the ROM points into or at that
body (then the body counts as data). The 957 C functions without ROM agreement that this finds are whole
effect pools (`SpreadShot_Create`, the fragment and slash pools, the red-pulse palette effect),
69 link session functions (the largest group), the single-precision soft-float routines
(`__addsf3` ... and `__cmpdf2`, `__truncdfsf2`, `__extendsfdf2`, `__make_dp`; double precision is
live), debug nudges (`Vanargand_UpdatePartDebugControls`), the wireless uni-packet path and more.
None is outside the C inventory. **Verified** as a rule: `dead_code.proven()` recomputes the set
on every ledger build and fails if an independent decode of every live body's bytes (Thumb at
every halfword, ARM at every word; unlisted functions by their declaration or bytes; the header
skipped) finds a branch, call or pc-relative address into it, if a function's mode disagrees with
its C file's compiler, if the game ran a member in ordinary play, or if the ROM entered a member in
a staged recipe (none did). Counts from one run of `reach.py` on branch `claude/wk-dead3` (base
`54ed80daea`). Source: `notes/unreachable_2026-12-07.md`, `notes/audit-reach_2026-12-07.md`,
`notes/audit-reach-2_2026-12-07.md`.

### D10. `Engine_SoftResetFromScript` (08227D64): 193 script commands no script uses

The script VM finds native code only through two command tables (built-in 0861418C, 6 rows;
engine 08E8791C, 8 rows; the only `Script_RegisterCommandTable` calls) and the 722-row registry
at 08603300 that `chara` and `command` search by key (`Script_GetActorFactory` (08225884) is its
only reader). Decoding every instruction of every procedure of the script image and of its main block
(`Script_RunMainBlock`), nested blocks
and expressions included, finds every `chara`/`command` key to be a constant, 532 keys used and
190 never used, and 3 native commands never used (`eval` 64C0, 0BB3, `map` C091). A row nothing
selects is not a root, which leaves 58 more C functions without agreement unreachable
(`Engine_SoftResetFromScript`, `Password_DecodeWordList`, the orbit background camera hold and
release, `Actor_CreateControllerFromScript`, `ScriptActor_StartAimSequenceFromScript` and the
directional sprite effect under it, ...). It also covers 300 functions that the ledger credits
as "staged on both engines": those staged recipes call script commands that no shipped script
contains, so their agreement is real but the game itself never runs them. **Verified** as a
rule: `dead_code.unused_script_rows()` rescans the image on every ledger build and fails on a
key that is not a constant; `dead_code.proven()` fails if a function run in ordinary play needs a
row it calls unused (none does), or if a function the ROM entered in a staged recipe is
unreachable even with every row a root. (Counts as of `claude/wk-dead3`: 58 and 300; at
`54ed80daea` they were 60 and 319, the difference being the checked resource rule.) It assumes the gcx image is the only bytecode the VM runs, as D1, D6
and D8 do. Source: `notes/unreachable_2026-12-07.md`.

One of the dead rows also turns the wrong way (ROM check, bugs5). 2D87's sample controller
(`Actor_CreateControllerFromScript`) steps its facing toward its target with
`Actor_StepFacingAngle` (0802CC94), which adds 4 when `targetAngleDelta > 3`, subtracts 4 when it is
at most -4, and otherwise adds the delta itself: a step written for `delta = target - facing`.
`Actor_RefreshTarget` and `Actor_FindTargetInFacingArc` store `facing - target` (+0x40:
`subs r1, r1, r0`, the body direction byte minus `Math_Atan2`), and the body direction, the
motion direction and `Math_Atan2` share one convention (`MotionPool_AdjustHeading` takes
`desired - current` and steps toward it). So the controller turns away from its target and
dithers 4 units either side of the opposite heading (with the default arc 0x80; a narrower `-E`
arc loses the target). A port that wires the row up should negate the delta. (bugs6: the
inconsistency is certain, which half is wrong is not quite. The controller's shot,
`Actor_OnTrackingAction`, launches at `body.direction + 0x80`, which aims at the target only
with the facing settled opposite it; if this family's body direction were the reverse of
`Math_Atan2`'s convention, the step and the shot would be right and the arc test in
`Actor_FindTargetInFacingArc` would be the half that is wrong, picking targets behind the actor.
Nothing ships that runs it.)

### D11. `CollectionBook_RefreshPage` (08213508): the collection book never changes page

`CollectionBook_UpdateMenu` (08213888) calls it only when its page-changed flag is nonzero. The
flag lives in r8, which the prologue sets to 0 (`movs r1, #0; mov r8, r1`) and nothing writes
again before the epilogue restores it (the C has `pageChanged = 0` and never sets it). No other
reference exists. So the book never redraws a whole page; the L/R page turn the flag was meant
for is missing. **Verified** by `tools/portcov/dead_code.py` group "collection book page
refresh" (data check `collection_book_page_flag`: the two writes of r8, the one guarded call).
Source: `notes/staged-frontier-13_2026-12-07.md`, `notes/unreachable_2026-12-07.md`.

### D12. `PassageBarrier_InitializeFromScript` (080506CC): cell gates only ever use the passage update

**Demoted to a candidate** (`dead_code.CANDIDATES`, checked and printed, not counted) by the second
audit (`notes/audit-reach-2_2026-12-07.md`): the script data check below still holds, but the
checked resource rule no longer excludes every body holding `UpdateForcedDirection`'s address (a
body some other word points into stays data), and 6 windows in decompressed terrain entries
(byte grids) count as roots. Missing: a tool check that decompressed AE6C output is read only as
grid bytes. The text below is the original argument.

*wk-dead4 (stays a candidate).* The 6 decompressed windows all lie in the nav-mesh section of their
entries (1134, 1136 at +715; 1189 +47C; 6E25 +2C4; 8B33 +25C; D25F +244). The new
`dead_code.terrain_data_failures()` follows every value derived from the unpacked copy through
`gen/code.s` (the result of `Terrain_UnpackHPResource`, and every load of the terrain map's four
fields +4/+0xC/+0x10/+0x14 through `gTerrainMap`, each tagged with its section; context-sensitive
across calls, loops to a fixpoint, stack slots and stack-passed arguments tracked) and reports a
word from the copy that is called, branched to, passed to an indirect call, handed to code outside
`gen/code.s` or stored to memory, and a pointer into the copy that is stored. It follows 581
functions; no use touches the nav section (81 sites touch grid, paths and boxes: route structures
keep path pointers, callbacks get grid values). One site is cleared by hand from the C types (`Trap_UpdateProbeContacts` stores
`gTerrainMap->traps[i].serial`, which the tracker sees as a map load with an unbounded index).
`dead_code.py` prints each window, its section and whether that section is clean. Still missing,
so not counted: (1) the section attribution assumes no reader of the grid, boxes or paths runs
past its own section into the nav meshes (indices come from the data's own counts and from actor
positions; not bounded by a tool), and that the map is reached only through `gTerrainMap`, both by
hand; (2) the 19 raw windows in PCM sample bodies that the checked resource rule now keeps as data
because some other word in data points into those bodies (for example words at 08CB1DC4 into the
sample 0829C448-082A0416); they need a rule for which data words are read as pointers.

The gate's update is `UpdatePassageBarrier` when bit 0 of its `-t` value is set (default 9),
`UpdateForcedDirection` when bit 1 is, and `UpdateConditionalBarrier` otherwise. The only
`chara 71BA` in the script image is in procedure 1071, which passes its second argument as
`-t`; procedure 1071's 29 calls pass 17 or 9, and its id appears nowhere else in the image. So
`PassageBarrier_UpdateForcedDirection` (08050404), `PassageBarrier_UpdateConditionalBarrier`
(080505BC), `PassageBarrier_TestForcedPassage` (08050310), `PassageBarrier_ClampPlayerEdge`
(080503A0) and `PassageBarrier_TestTraversalMode` (08050574) never run. **Verified** by
`dead_code.py` group "cell gate forced and conditional updates" (data check `cell_gate_flags`,
the main block included). The address of `UpdateForcedDirection` also occurs as 25 four-byte
windows in data, 21 inside PCM sample bodies of the MP2K voicegroups (`tools/m4a.py`) and 4 inside
LZ77 terrain entries (archive `AE6C`); the resource rule (`dead_code.resource_rules()`) excludes
exactly those bytes, rechecking each build that the terrain archive's only reader decompresses
every entry first (all 528 are LZ77 streams), that no known pointer points into the excluded
bytes, and scanning every decompressed LZ77 entry as data instead.
Source: `notes/staged-frontier-13_2026-12-07.md`, `notes/unreachable_2026-12-07.md`,
`notes/audit-reach_2026-12-07.md`.

### D13. `Player_UpdateChargedBurst` (08144408): player sequence 16 is never entered

The three player movement updates (`Player_UpdateActionModeMovement`,
`Player_UpdateInteractionMovement`, `Player_UpdateLinkModeMovement`) run
`TABLE[player->tetherMode]` from the sequence tables 08610B70, 08610C0C and 08610D88. Row 16 is
`Player_UpdateChargedBurst` in the first and third (null in the second); it creates the charged
burst effect (`ChargedBurst_Create` and its eleven callbacks and helpers). No code ever sets
`tetherMode` (byte `Player + 0x457`) to 16: the 375 calls of `ActorSequence_Begin` and
`Player_SetTetherMode` pass constants 0-15 and 17-38 (one passes the result of
`Player_SelectRequestedActionMode`, which returns 2, 10, 11, 19 or `tetherMode` itself), and the
direct stores (`Countdown_Tick`, `TetherActor_Tick`, the dark generator, the link movement code,
...) store 0, 1, 4, 36 or 37. So the burst never appears on hardware; the effect looks like a cut
attack (the tables keep its row). **Verified** by `tools/portcov/dead_code.py` group "player
charged burst sequence" (data check `player_sequence_16`): `field_accesses()` tracks constants and
base offsets through every function of `gen/code.s` (joined at labels, forgotten at loop heads)
and lists every store that overlaps the byte, every setter call and every place the field's
address is handed on; the tables must be indexed only by that byte. Three word stores at offset
0x454 are to other structures (`MessageMenu`, `Bee`, `PlayStatsScreen`, by the matched C's types).
Limits: an address computed in another function and passed in without the field's own offset, or
copied through a loop, is not tracked. Source: `notes/unreachable_2026-12-07.md` (wk-dead3).

### D14. `Sprite_RenderCameraRelativeList` (08214D20): the camera-relative render set is never installed

`Terrain_LoadFromScript` (`command 30AD`) and `Terrain_SetRenderModeFromScript` (`command 7539`)
install `SpriteOam_QueueCameraRelativeSprites`, `Sprite_RenderCameraRelativeList` and the veneer
`sub_0821964C` (which runs the IWRAM copy of `AnimSprite_RenderCameraRelativeListArm`, 03000CE8)
only for a nonzero `-v`. The six 30AD calls in the script image pass no `-v`, the six 7539 calls
pass `-v 0`; both functions are entered only through their registry rows. The default projected
set is the only one the game uses. **Verified** by `dead_code.py` group "camera-relative render
list" (data check `terrain_render_mode`). Source: `notes/play10_2026-12-09.md`,
`notes/rereview10_2026-12-09.md`.

### D15. `PuzzleBlock_UpdateObjectFlash` (0800542C): puzzle block flag bit 2 is never set

`PuzzleBlock_CreateObject` starts a block in the flash update instead of the idle one when its
flags have bit 2. Its only caller is `PuzzleBlock_CreateFromScript` (`command E02A`), whose flags
are `-f` (plus bit 4 for `-M`); the script image passes 0, 1 and 32. **Verified** by group "puzzle
block flash" (data check `puzzle_block_flags`; `proc_1677 27 1060 ...` passes 1060 as a
coordinate, not procedure 1060, and is listed in the reviewed numbers of `tools/portcov/dead_code.py`).

### D16. `PuzzleBlock_PlayObjectSplashEffect` (08004A34): entry 1 of the per-type effect table never runs

`PuzzleBlock_Update` calls `sPuzzleBlockTypeCallbacks[type]` only in mode 3. Mode 3 is written by
`PuzzleBlock_StopSelectedObject`, which skips type 1, and by `PuzzleBlock_UpdateObjectIdle` only
in its type-not-1 branch (type 1 disappears through `PuzzleBlock_UpdateObjectDisappearance`); the
type is set only at creation. **Verified** (code-only argument, by reading the matched C) by group
"puzzle block type-1 splash", which allows no other reference to the function or the entry.

### D17. `LightFixture_UpdateRouteMotion` (08008F00) and `LightFixture_UpdateFollowMotion`: fixtures never move

`LightFixture_UpdateAll` runs them for motion 1 and 2, which only `LightFixture_ScriptCreate`
(`command 2E1C`) sets, for `-r` and `-t`. Neither 2E1C in the script image (procedures 1173 and
1174) passes either. **Candidate** (`dead_code.CANDIDATES` "light fixture motion", data check
`light_fixture_motion` passes; not counted): the address 08008F00 occurs as byte windows in data
(08761A47, 08DD6425, three in decompressed entry 087AC560) that the resource rule keeps.

### D18. `FallingObject_ReceiveHit` (0800CBAC): no falling object has a hit collider

`FallingObject_Create` allocates the collider and its callback only for flags bit 0. Its only
caller is `FallingObject_CreateFromScript` (`command 2B8C`); the script image passes `-f` 2 or 0.
(The callback would also subtract damage only for a hit with flag 8, doubled; it never runs.)
**Verified** by group "falling object hit collider" (data check `falling_object_flags`;
`cmd E7CA i: 1232` is a song id, listed in the reviewed numbers of `tools/portcov/dead_code.py`).

### D19. `FallingObjectManager_ClearGlobal` (0800CBA0): nothing calls it

No call, branch or code address load names it; `FallingObjectManager_Destroy` clears the global
itself. Its address occurs at 08692CA5 in compressed map 5524. The only aligned word into that
stream is in compressed map 3334. Both maps enter through the cached map loader, which passes
the compressed bytes to the BIOS decoder. The resource rule verifies those inputs and still
scans the decompressed bytes. **Verified** by group "falling object manager clear".

### D20. `AnimatedHazard_Noop` (08012134): hazard state 0 is never dispatched

It is entry 0 of the table `sAnimatedHazardStateCallbacks` at 08604B6C, which `AnimatedHazard_Update` calls by
`state`; `AnimatedHazardManager_Update` calls that only for active hazards. State 0 is set only by
`AnimatedHazard_Deactivate`, which clears `active` in the same call; `AnimatedHazard_Create` and
`AnimatedHazard_CreateProximity` set state 2 or 1 before `active = 1`; every other writer sets 3,
4 or 5; nothing outside the unit reaches the manager's hazards. **Verified** (code-only argument)
by group "animated hazard state 0", which allows only `AnimatedHazard_Update`'s load of the table
base and no other reference to the function or the entry.

### D21. `EffectManager_ClearGlobal` (0800A800): nothing calls it

No call, branch or code address load names it; `EffectManager_DestroyManager` clears
`gEffectManager` itself. **Candidate** ("homing effect global clear", not counted): its address
occurs as an unaligned byte window at 08C62BEB (a run of halfword pairs) and as four windows in
decompressed entry 086F2C7C, data the resource rule keeps.

### D22. `SlidingDoors_SetActive` (0801E630) and three more: sliding door messages 2-5 are never sent

`SlidingDoors_UpdateController` reads the queued messages addressed to its chara name and calls
`SlidingDoors_BeginActivation`, `BeginDeactivation`, `SetActive`, `SetInactive`, `Lock` or `Unlock`
for a first value of 0-5. The queue has two posters: `mesg` (command 22FF, `Script_SendMessage`) and
the scene effect queue, which posts only id 0x382F. Both controllers (`chara 6D69`, procedures
1094 and 1095) are named 0x6D69, every `mesg` names a constant target, and the five `mesg 0x6d69`
(procedures 1721-1725) send 0 or 1 first. **Verified** for `SetActive`, `SetInactive` and `Unlock` by group
"sliding door messages 2, 3 and 5" (data check `sliding_door_messages`). `SlidingDoors_Lock`
remains a candidate. Its address 0801E700 occurs unaligned at 08686467 in compressed map 4CC3,
and the Thumb address 0801E701 occurs at +0x1647 of the decompressed map at 0879ED00. The
resource rule keeps both windows.

The two dead setters are also wrong (ROM check). `SetActive` stores variant 1 with
`SlidingDoors_UpdateActiveIdle` and pose 0 (+0x39), `SetInactive` variant 0 with pose 2; every live
path pairs them the other way (`SlidingDoors_InitPlacement`: variant 0 pose 0, variant 1 pose 2;
`SlidingDoors_AnimateActive` ends on pose 2 as variant 1, `SlidingDoors_AnimateInactive` on pose 0
as variant 0). Neither setter updates the door's terrain cell either, which the live paths do. A
sent message 2 or 3 would show the opposite door frame and leave passability unchanged. A port
that wires these messages up should swap the poses and set the cell as `InitPlacement` does.

### D23. `SlidingDoors_ClearSelection` (0801EBE4): nothing calls it

The only address match is the unaligned word at 084749AF inside a DirectSound sample. Three
aligned words that look like references into the wave cross into a GCX keyword and its u16
callback operand. The `sliding_doors_clear_selection` check verifies the sample and those
boundaries. See the [wave audit](../notes/cx-step_2026-12-10.md).

### D24. `SceneCommands_CreateOrbitingParticles` (08020FE4) and `SceneCommands_FadePalette` (080210B0): screen commands 2 and 4 are never sent

`SceneCommands_Dispatch`, the only receiver of kind 7 (`SceneCommands_TaskInit`), calls them for
commands 2 and 4 (jump-table cases of their own). No cutscene step sends either to kind 7 (the
screen commands sent are fade, particles_at, quake, quake_stop, particles_stop, blend_palette,
flash and done), no `command DDD0` packet goes to kind 7 (every `-k` is 2, 4 or 5), and the C
senders of `SceneMessages_Send` send other kinds or other commands. **Candidate** ("screen commands
2 and 4", not counted; data check `screen_commands_2_4` passes): it shares the open input of
"player cues 41 and 42", the cutscene starts from the variable r700[0x2b0], which are walked only
from the values their own procedures assign.

### D25. `FloatingEffect_RiseAndShrink` (08016B78): a floating item effect whose player is gone

`FloatingEffect_Wait` enters state 5 (entry 5 of `sFloatingEffectStateCallbacks`, 08604C78) when a
mode-0 effect (an item flying to the player who collected it) ends its wait and `gPlayers[index]`
is NULL. In single-player play the slot is cleared only when the player task is destroyed, which
happens in the scene-change pass that also kills the floating effect manager, so the manager never
updates with the slot empty. The previously proposed link slot clearer, `Player_OnDestroy`,
is installed only by `LinkPlayer_CreateTask`, which has no ROM entry reference. The group
remains a **candidate** pending a lifetime proof for the ordinary player task in link play.

### D26. `ImpactParticleGroup_UpdateFrozen` (08014330): impact particles paused

`ImpactParticleManager_Update` calls it for every live group while `gEnginePauseFlags` is nonzero.
The manager is a task of list 10, whose pause mask is 0xF (`sTaskListsInit`), and
`TaskSystem_RunFrame` skips the whole list while any of those bits is set; every store to the flags
sets a bit of 0xF or clears them. So the branch runs only if a pause bit is set during list 10's
own pass, before the manager's turn. A task created after the manager links ahead of it, and a
script can set bit 8 at once with `command 6206` (`ScriptUtility_SetControlFlagFromScript`).
The checked light-fixture script defers that command to list 3 or 5. The list-10 task audit
found zero route and fragment callbacks, distinct state tables for the other effect pools,
and item and bee callbacks for loot deposits. The group remains a **candidate** while the
other list-10 callback edges are open. See the [runner audit](../notes/cx-step_2026-12-10.md#same-pass-pause-in-task-list-10).

### D27. `NidhoggrDuelMove_ScriptStand` (0802A758) and nine more: NidhoggrDuel handlers nothing selects

The interior Nidhoggr's script steps come from `sNidhoggrDuelScriptSteps`
(08604FF0) by `base.actionPhase` in script mode, which `NidhoggrDuel_DispatchCommands` sets from a scene command (0 -> 0,
1 -> 1, 10 -> 2, 11 -> 3, 29 -> 4, 30 -> 5, 31 -> 6, 32 -> 7, 18 -> 8) and
`NidhoggrDuel_InitFromScript` from `-D` for a locked actor (0 -> 1 with move 10, 1 -> 0, 2 -> 4,
3 -> 3). Steps 1 (`NidhoggrDuelScript_Turn`), 2 (`NidhoggrDuelScript_Emerge`),
5, 6 and 7 (`NidhoggrDuelScript_Feint`, `_Rise`, `_RiseFast`) need commands 1, 10, 30,
31 or 32; moves 11 (`NidhoggrDuelMove_Emerge`) and 14-16
(`NidhoggrDuelMove_Feint`, `NidhoggrDuelMove_Rise`,
`NidhoggrDuelMove_RiseFast`) are requested only by steps 2, 5, 6 and 7; move 10
(`NidhoggrDuelMove_ScriptStand`) only by `-D 0` on a locked actor. The actor's receiver is
(its `chara` name, kind 4). The scripts place four (`chara 917F 917F`, procedures 4339,
4862, 4918, 6425): the two locked ones pass `-D 2` and `-D 3`. Every `command DDD0` that can reach
(0x917F, kind 4) sends 0, 17 or 18 (the two with a variable receiver take it from `proc_1154`,
whose ids exclude 0x917F); the C senders use kind 5, kind 4 with id 0x7C56 and command 0x41, or
(result game) kind 5; no walked cutscene message and no ROM bytes at any offset form a message to
(0x917F, 4) with one of the five commands. Data check `nidhoggr_duel_commands`.
**Candidate** ("nidhoggr duel unselected handlers", not counted): the cutscene walk shares the hole
of the player cue and screen command candidates (D24), a start variable that unbounded script
writes may leave at a value whose walk reads RAM pointers.

### D28. `NidhoggrDuelMinion_UpdateInactive` (08045F44): minion state 0 is never dispatched

An empty function, entry 0 of the minion state table `sNidhoggrDuelMinionStateHandlers` at 086059A4, which
`NidhoggrDuelMinion_Update` calls by `state`; `NidhoggrDuelMinionPool_Update` calls that only for
active minions. State 0 is set only by `NidhoggrDuelMinion_Deactivate` (called only from the
state-3 handler `UpdateDying`), which clears `active` in the same call; the pool's task memory
starts cleared (`Task_Create`), `NidhoggrDuelMinion_Initialize` sets `active = 0`, and
`NidhoggrDuelMinionPool_SpawnActor` sets state 1 with `active = 1`; the other writers set 2 or 3.
**Verified** by group "nidhoggr duel minion state 0" (data check `nidhoggr_minion_states`: every
`NidhoggrDuelMinion_SetState` call site and its constant, and Deactivate's only caller).

### D29. `StagedEffect_WaitForScript` (0804D910) and `StagedEffect_CheckScriptCompletion` (0804D8AC): the `-O` script wait is unused

`StagedEffect_Initialize` starts in state 0 (`WaitForScript`, entry 0 of
`sStagedEffectStateHandlers`, 08605A58, which polls `CheckScriptCompletion`) only for a nonzero
keyword `O`; otherwise in state 1, and every later state change moves forward from 1. StagedEffect
is created only by `chara 28CB` (`StagedEffect_CreateFromScript`, its registry row; no C caller),
and the three `chara 0x28cb` lines (procedure 1151) pass `-p`, `-h`, `-m` and `-e`, never
`-O`. **Verified** by group "staged effect script wait" (data check `staged_effect_script`).

### D30. `TetherActor_BeginKindFourStateTen` (0804A0A4) and three more: coffin kind 4 and the default kind are unused

The coffin's display states 9 (`TetherActor_UpdateDisplayDeparture`, 0804C5B4) and 10
(`TetherActor_UpdateDisplayReturn`, 0804C658) are entered only through
`TetherActor_BeginKindFourStateNine` / `Ten`, which return 0 unless the coffin's `kind` is 4. The
kind is written only by `TetherActor_InitKindFromScript`, from the creating `chara 0B50`'s `-k` or,
without one, `TetherActor_GetConfiguredKind` (0804A418). The two coffin `chara` lines (procedures
837 and 3588) pass `-k 8` and `-k 9`, and their `-a` (the initial state) is absent or 0; the
other state writers use constants other than 9 and 10. `WarpCircle_Initialize` calls
`BeginKindFourStateTen` only for a nonzero `-w`, which neither `chara A8F1` (slot 960) passes.
**Verified** by groups "coffin kind-4 display states" (BeginKindFourStateTen and the two state
functions) and "coffin configured kind" (data check `coffin_kind_four`).
`TetherActor_BeginKindFourStateNine` itself is live: `WarpCircle_BeginPlayerInteraction` calls it
when Django steps onto a circle with the coffin nearby, and it returns 0 for kinds 8 and 9 (so no
recipe can show it, but it runs).

### D31. `ContactActor_UpdateRandomWalk` (0804331C) and `ContactActor_UpdateInactive` (08043A98): two Count contact-pool states never dispatch

The state table at 086058FC in `src/bosses/count/ContactActorPool_Update.c` contains
random walk at index 3 and inactive at index 8. The only state writers are the
initializer, pool start, damage callback, and the local state handlers. None stores 3.
`ContactActor_UpdateAwaitHide` is the sole writer of 8 and requires `hideRequested`.
The pool update checks that flag before the slot loop and instead calls
`ContactActorPool_HideSlots`, which clears the pool's state. The only other
non-initialization store to the flag comes after the entire slot loop. The flag
is clear throughout every dispatch pass. Shipped scripts cannot set either state.
**Reachability** inferred from the state writers and the ROM dispatch. A port can retain
the handlers for completeness. Neither is needed to replay the shipped pool lifecycle.

### D32. `CountBats_UpdateIdle` (080441CC): active bats never dispatch state 0

In `src/bosses/count/CountBats_UpdateIdle.c` this no-op is the first entry in the
pool's state table. `CountBats_Update` calls it only through slots with their
`activeMask` bit set. Initialization clears the mask and writes state 0.
Both paired spawners set state 1 before setting the bit, and the charge spawner
sets 3. The other transitions write 2, 3 or 4, and hiding a slot clears the bit.
Shipped scripts do not write these slots. **Reachability** inferred from the
state and mask writers. A port can leave the entry in place as an inactive-slot
sentinel.

### D33. `Vorn_UpdateAnimationRetries` (080AFBF4): the delayed animation never retries

* **Code.** In `src/monsters/vorn/vorn_think.c`, the phase starts an animation
  and sets the retry counter at context offset 0x696 to zero. Completion
  checks the counter and would restart the animation, decrement the count
  and increment its animation flags if the count were positive.
* **GBA (ROM instruction check).** The initial store at 080AFC66 writes zero.
  The completed animation loads the byte at 080AFCAC and branches past the
  repeat at 080AFCB0 if it is zero. The only other writer decrements it
  inside that repeat. The object is cleared on creation. The intervening
  contact and animation callbacks use other fields, including the adjacent
  timer at 0x697.
* **Reachable.** The handler is in the Vorn's phase-0 action table. The
  ordinary `t77` replay covers it. The repeat branch has no producer for a
  positive retry count in shipped behavior.
* **Port and potential.** Preserve the single animation and transition to
  response pursuit. Removing the dead repeat preserves the random draw
  count. No exploit is known.

### D34. `Mummy_TryDirectPursuit` (080D6608): the same-cell route request is unreachable

* **Code.** In `src/monsters/mummy/mummy_entry.c`, direct pursuit immediately
  succeeds if the Mummy and its target occupy the same cell. After a
  failed terrain scan it tries to start a straight route if the cooldown
  is clear and those cells are equal.
* **GBA (ROM instruction check).** The equality at +0x42 returns success
  immediately. The terrain scan calls the cell traversal query, which has
  no actor argument and does not update actor cells. The equality at
  +0x1A2 compares the unchanged Mummy cell to the same saved goal.
  The call to `Mummy_RequestStraightRoute` at +0x1A8 cannot run.
* **Reachable.** `Mummy_TryEngageTarget` calls direct pursuit. The
  `pilot-continuous` replay covers the function. The second equality
  branch is dead for every cell and cooldown.
* **Port and potential.** Preserve the immediate success when sharing a cell
  and the ordinary fallback on a failed scan. No exploit is known.

### D35. `SceneActorTarget_FindNearbyPlayer` (080EC024) and `SceneActor_FindNearbyPlayerTarget` (080F0840): two player scans stop after slot zero

* **Code.** In `src/monsters/octopus.c` and `src/monsters/ivy/ivy.c`, the
  capture target search increments the player pointer and decrements a
  signed loop counter. It starts that counter at zero and continues only
  while the counter is nonnegative, so it examines `gPlayers[0]` only.
  It reads like a `for (i = PLAYERS - 1; i >= 0; i--)` loop built with a
  player count of one. Other reactions do target `gPlayers[1]`–`[3]`
  (`SceneActorReaction_HandleColliderContact`), so whether the one-slot
  scan was intended is unknown.
* **GBA (ROM instruction check).** The Octopus function initializes r7
  to zero at +0x5A and decrements it at +0xAA. The Ivy counterpart uses
  the same initialization at +0x5A and decrement at +0xB6. The signed
  continuation fails after the first iteration even if slot zero is
  empty or its actor is filtered out.
* **Reachable.** The `octopus-4855-capture-throw` and `pilot-continuous`
  replays reach both searches in single-player, where slot zero is the
  only player and the result is the same as a full scan. With link play
  (needs a peer, not tested) the scan would ignore players in slots 1–3;
  whether link play puts an Octopus or Ivy in a shared scene is unknown.
* **Port and potential.** Preserve selection from slot zero. There is no
  single-player effect; the link effect is unknown.

### D36. `ActorPhase_UpdateAcceleratingTrail` (080F8010) and `Axe_UpdateDamageSpin` (080F9974): the trail's rotation cue never plays

* **Code.** In `src/monsters/axe/actor_phase.c` and
  `src/monsters/axe/axe.c`, the trail subtracts an unsigned byte speed
  from its angle and stores the result back to an angle byte. The sound
  condition compares the old angle against the wide result of the
  subtraction. Since the speed is nonnegative, that result never exceeds
  the old angle, even when the byte store wraps.
* **GBA (ROM instruction check).** Both routines perform `strb` and
  then signed-compare the untruncated result still in the same register.
  The compares at 080F8094 and 080F9AD4 skip song 0x169 for every input.
  Other Axe rotation controls compare the angle after reloading its byte.
* **Reachable.** The `pilot-axe-3998-fight` replay covers the accelerating
  trail control. The damage-spin control is installed as the held-control
  callback. Its execution in ordinary play was not verified. Both sound
  branches are dead for every input.
* **Port and potential.** Preserve the wrapping angle and silence on
  those two branches. The result affects only the rotation cue.

### D37. `Sabata_UpdatePresentation` (0817F9C0): alternate hit palette restores are unreachable

* **Code.** In `src/bosses/sabata/Sabata_UpdatePresentation.c`, expiry of
  the hit palette timer selects three alternate banks for values 0, 1
  and 2, with a fourth bank as the default. The selector
  `Sabata_GetPaletteBank` (0817A234) in `position_search.c` returns
  0x34 for every actor.
* **GBA (ROM instruction check).** The call at +0x29E returns immediate
  0x34. The comparisons at +0x2A2, +0x2C0 and +0x2D0 cannot reach their
  alternate banks. The store at +0x2EC always uses the default bank when
  the hit palette delay expires.
* **Reachable.** The timer is set to 10 by `Sabata_ApplyPendingDamage`.
  The alternate arms are dead for every timer value and script input.
* **Port and potential.** Use the default bank on expiry. No exploit is
  known.

### D38. `Armor_UpdatePartOrbit` (0818CB30): the orbit timer can only select the lunge

* **Code.** In `src/monsters/armor/Armor_UpdatePartOrbit.c`, expiry of
  the orbit timer dispatches the group's mode. Modes 2, 3 and 4 select
  the wave, lunge and spinning approach respectively. The group
  initializer `Armor_InitParts` (0818E5E4) finishes with mode 3 for every
  Armor kind. The group queues never set that mode to another value.
* **GBA (ROM instruction check).** The orbit update reads group +0x5C0
  at +0x92 and tests 3, 2 and 4. At +0xC2 it copies the selected value
  to the part's state byte at +0x11F. The falling-part queue sets a
  part's state to 6 directly. It leaves the shared selector at +0x5C0.
* **Reachable.** The transitions from orbit to states 2 and 4 are dead.
  No scripted kind or scene message sets their selector values. This
  finding concerns the route from the orbit timer.
* **Port and potential.** Keep mode 3 as the group default and preserve
  the separate falling-part action. No shipped effect from the unused
  selector cases is known.

### D39. `Hresvelgr_UpdateTetherSequence` (0819D84C): the tether action skips its fourth animation

* **Code.** `src/bosses/hresvelgr/Hresvelgr_UpdateTetherSequence.c`
  resets its behavior state to 0 on entry. States 0 and 1 advance
  to 1 and 2. When animation 0xD ends or a tether request is pending,
  state 2 goes directly to terminal state 4. State 3 would request
  animation 0x18 and wait for it to finish.
* **GBA (ROM instruction check).** The state-2 exit loads immediate
  4 at +0x9A before calling `ActionState_SetState`. The retained
  jump-table row for state 3 reads the timer and selects 0x18 at +0xA8.
* **Reachable.** `Hresvelgr_UpdatePrimaryBehavior` selects the handler
  in slot 7, and `Hresvelgr_SelectNextBehavior` requests a fresh entry
  when selecting each behavior. A save-0023 ROM replay with
  `pilot-hresvelgr-full-battle` inputs entered the handler 2,100 times.
  The ROM probe recorded 890 visits to state 0, 490 to state 1, 715 to
  state 2 and five to state 4. State 3 has no incoming transition.
* **Port and potential.** Preserve the direct advance to state 4 and
  the resulting timing of the next behavior.

### D40. `Vanargand_Init` (081AE0C0): the intro mode field is overwritten before the first update

* **Code.** The `-D 1` and `-D 3` cases in
  `src/bosses/vanargand/Vanargand_Init.c` start different intro actions
  and set the body mode field to 1. Common initialization later resets
  that field to 0. The action and animation selectors are separate fields.
* **GBA (ROM instruction check).** The two intro branches write 1 to
  actor +0x5C2 at +0xC0A and +0x11D8. The remaining setup goes through
  the same child and pool initialization and writes zero to +0x5C2 at
  +0x135C. The actor's first update sees zero.
* **Reachable.** Shipped 7C56 scene spawns include both `-D 1` and
  `-D 3`. The value 1 is overwritten before an actor update can use it.
* **Port and potential.** Preserve the chosen intro action and the
  body mode of zero on the first update.

### D41. `Vanargand_UpdatePartPairedStrike` (081B1F74): the paired strike skips phases 3 through 5

* **Code.** In `src/bosses/vanargand/vanargand_parts.c`, outer action
  5 starts at local phase 0 and advances through 1 and 2. Both
  impact branches in phase 2 set phase 6 and mark the part finished.
  The two-part branch also initializes a retreat track. Phases 3,
  4 and 5 retain repeated impact bursts, retreat motion and a wait.
  Phase 3 has no incoming transition, and phases 4 and 5 can only
  follow it inside this action.
* **GBA (verified).** The ROM selects phase 6 at +0x406 and +0x43E.
  In the stock save-0070 replay with `pilot-vanargand-defeat` inputs,
  the probes recorded 8 two-part impact branches and 5 single-part
  impact branches, with 13 phase-6 visits and no hits in phases 3–5.
* **Reachable.** The paired strike runs in scene 6165. A new request
  from the sequenced or synchronized pair attack starts this action
  at phase 0. Damage can replace the outer action but supplies no
  entry into the skipped phases. The synchronized attack separately
  requests outer action 6 for its timed burst.
* **Port and potential.** Preserve the direct return to readiness
  after the impact and the separate timed burst when requested.

### D42. `WarpCircle_RaiseLift` (08052660) and three more: the warp circle's raise, disabled and retract states

`WarpCircle_ConsumeTriggers` installs `RaiseLift` only for scene message command 5 (6 gives
`LowerLift`); a warp circle registers receiver kind 10 with its tag as the id, and
`SceneMessages_Enqueue` delivers only to an exact id and kind. No C caller of `SceneMessages_Send`
sends to kind 10, the 51 `command DDD0` packets use `-k` 2, 4 or 5 (procedure 1678 passes its
argument, and both callers pass 5), and of the 240 cutscenes' kind-10 messages (every step
scanned) none carries command 5 (demo 93 sends command 6 to circle 0x1acf). `WarpCircle_HoldLift` (08052744)
is installed only by `RaiseLift`. `WarpCircle_TickDisabled` (08052640) is installed by
`WarpCircle_Initialize` only under keyword `D`; the circle is created only by `chara A8F1`
(registry row, no C caller), and its two sites (procedure 960) pass no `-D` (the option letters are
fixed bytes; only values come from arguments). `WarpCircle_RetractSegments` (08052E04) has no
branch, literal or ROM word naming it, and the function before it ends in `bx r0`. No link-only
path sends or creates any of these. **Verified** by groups "warp circle disabled"
(`warp_circle_no_disabled`) and "warp circle retract segments" (ledger 17, proposed by play20).
"warp circle lift" (data check `warp_circle_no_raise`, passes) is a candidate since ledger 19
(DECISIONS row 22): its cutscene part shares the r700[0x2b0] start-variable hole.

### D43. `HitSwitch_UpdateBobbing` (08054410) and two more: the bobbing hit switch is unused

`HitSwitch_InitEntryFromScript` installs `UpdateBobbing` (or `UpdateCompletedBobbing` for a switch
already completed) only when the entry kind, read from the creating `command 1E98`'s `-t`, is
nonzero; the kind is read only there. The only `command 1E98` (procedure 1090, slot 1089) passes `-t 0 -W 0`
(static), and `HitSwitch_AddFromScript` is reached only through that registry row.
`AnimateBobbingCompletion` follows only from `UpdateBobbing`, and `UpdateCompletedBobbing` only
from it and the completed branch. **Verified** by group "hit switch bobbing" (data check
`hit_switch_static`; ledger 17, proposed by play20).

### D44. `Armor_UpdateAlignedStrikeDecision` (08189D04) and two more: Armor kinds 10, 14 and 15 are unused

The same finding as D6 (kept there with the kinds' other branches); this entry records its
verification as a dead group.

`Armor_DispatchTypeUpdate` runs sArmorTypeUpdateCallbacks[kind] (0824F0CC) with the kind at
+0xB38. The kind is stored only by `Armor_InitFromScript` (zero, then the spawn's `-t`), which only
`Armor_Create` calls, which only `chara E043`'s registry row creates. The 13 E043 spawns (procedures
1628-1639, 7698) pass constant `-t` 0-9, 11, 12 and 13; no procedure passes it as an argument. The
other store at +0xB38 in the code (`ScriptActor_SetActionFlagsFromScript`) writes a `struct Player`.
So entries 10 (`Armor_UpdateAlignedStrikeDecision`), 14 (`Armor_UpdatePrimaryBehaviorByInverseFlag`)
and 15 (`Armor_UpdateSecondaryBehaviorByInverseFlag`) never run. **Verified** by group "armor kinds
10, 14 and 15" (data check `armor_kinds`; ledger 22, proposed by play29).

### D45. `Nidhoggr_UpdateRetreat` (08196674): Nidhoggr behavior 7 is unused

Behavior 7 of gNidhoggrBehaviorCallbacks (0824F5C0). The behavior byte (+0x7249) is stored only by
`Nidhoggr_SetBehavior`, and every call of it passes a constant: 0-6 and 10-18. Entries 8 and 9
(NIDHOGGR_BEHAVIOR_EFFECT_ATTACK_8 and _9) are never selected either, but they share
`Nidhoggr_UpdateEffectAttack` with entry 10, so no code is lost; the part-damage and part-sequence
switches still group 8 with the first part phase and 9 with the second. **Verified** by group
"nidhoggr behavior 7" (data check `nidhoggr_behavior_7`; ledger 22, proposed by play28).

### D46. `Nidhoggr_UpdatePartAnimation1E` (08192C18) and three more: part states 0x28, 0x29, 0x30 and 0x31

gNidhoggrPartStateCallbacks (0824F364) entries 0x28, 0x29 (`1E`, `1F`), 0x30 and 0x31 (`26`, `27`).
A part state is stored only by `Nidhoggr_ChangeCompletedPartState` and `SceneAnimation_SetSlotState`.
Their callers pass constants (0-4, 6-9, 11-14, 0x10-0x15, 0x32-0x38, slot states 0, 5, 10, 15), the
initial table (0, 0x10, 0x11, 0x12, 0x14) or a random selector's counter plus a base. The counters
(flags[7], flags[8]) are reset to 0 above 5, so the selectors reach 0x16-0x1b, 0x1c-0x21, 0x22-0x27,
0x2a-0x2f, 0x39-0x3e and 0x3f-0x44: the four states fall in the gaps. **Verified** by group
"nidhoggr part states 0x28-0x31" (data check `nidhoggr_part_states`; ledger 22, proposed by play27
and play28).

### D47. `Nidhoggr_ApplyPartDamage` (08193D34): the deck parts' grab callback (candidate)

`Nidhoggr_InitParts` registers it as every part's `onTarget` and sets the target's flag bit 0 in the
same loop; every later write ORs bit 0 in, none clears it. `onTarget` is called by Dark Fang
(PlayerGrab_Hit, inlined in `Player_UpdateGrabMotion`) on a target from `Player_FindNearestVisibleTarget`, which skips flag bit 0, as
do `Player_SelectNearestMotionTarget` and `TargetRegistry_FindById`; `TargetRegistry_FindNearestInCone`
(flag-1 targets only) has no caller. A probe (play28, bank 0045, full trance gauge) found no bite
start at three spots. Held as a candidate (ledger 22): no ROM check yet bounds every indirect call
through the interworking veneer that could reach `onTarget`.

### D48. `StoryCharacter_ProcessDirectionMessages` (081C6780): a B-button test walks the character to a random point

* **Code.** After handling its direction messages (kinds 3 and 4), the function tests
  `gPadState[0].pressed & B_BUTTON` (ROM: literal `gPadState` at +0xE6) and, if set, picks x and z
  in 1024..2047 from the random table, y 256, and installs `Actor_UpdateWalkToPosition`. No other
  NPC reads the pad; it is a debug walk test left in. It runs every frame from
  `StoryCharacter_OnUpdateDisplay`.
* **Reachable.** No, from the code only (bugs16): the actor's only creator,
  `StoryCharacter_CreateFromScript` (081C6B84), is registry key BD3D, and
  `dead_code.script_usage()` finds BD3D among the keys no shipped script uses (D10). The ledger
  runs it only in the staged recipe `staged-story-character-bd3d`. It belongs with D10's unused
  commands; kept as its own entry because a port or a mod that revives the command gets the
  debug walk.
* **Fix.** `#ifdef UBFIX`: drop the B-button block.

### D49. `SabataMove_HitRecoil` (0817E424): a Sabata move outside the move table

A complete move in Sabata's style (`src/bosses/sabata/reactions.c`): it plays sequence 0x11A, slides
him back along `hitDirection` while `hitSpeed` decays by 3/8 each frame, settles through sequences
0x11C and 0x11E, then stands (0xF4) and finishes. Nothing reaches it: `sSabataMoves`
(`Sabata_StartRequestedMove`) has 16 entries and this is not one of them, and the ROM holds no
`bl` to it and no word 0817E424 or 0817E425 (checked by a scan of the whole image, rv-boss-sabata-
nidhoggr). The shipped knockback and stagger (`SabataMove_Knockback`, `SabataMove_Stagger`) use
the same two members, so it is probably an earlier version of one of them. It is one of D3's 750
never-called functions; listed on its own because a mod that adds a move to the table can revive
it.

## Logic bugs

### L1. `SunClock_TickFrame` (08228848): the clock skips the last day of the month

* **Code.** At midnight it increments the day and carries into the next month when
  `day >= Clock_DaysInMonth(year, month)`; the test should be `>`. So the night before a month's
  last day rolls straight to day 1 of the next month (and recomputes the weekday).
* **GBA (verified).** January 30 23:59:59 becomes 2025-02-01 (Saturday) for one input tick;
  the next RTC resync (`Clock_SyncFromRtc`, 08229380, requested every in-game minute) restores
  January 31 (Friday). A January 29 control advances normally.
* **Trigger.** Cartridge clock 2025-01-30 23:59:46 before boot, enter Django's home from
  checkpoint `0007.sav`. Replays: `tests/glitch/calendar-skips-last-day.txt`,
  `tests/glitch/calendar-midnight-control.txt`.
* **Reachable.** Yes, at that midnight of every month. **Potential.** None seen: the wrong date
  lasts one frame and nothing visible changed. Whether a date-keyed event could sample it in
  that frame is unknown. Source: `notes/unintended-behavior-catalog.md`.

### L2. `Hresvelgr_PlayNearestPointTravel` (081A0B20): call with a missing argument

Calls `Path_SnapToNearestPoint` (0821EA04) with three arguments where it takes four; r3 is left
over from `Hresvelgr_GetTravelTarget`. The callee never reads it (inferred from its C), so
nothing happens.

### L3. `SceneStimulus_FindExclusionRegionSlot` (0822B9E4): exclusion box slot 0 is never used

* **Code.** It scans the 16 exclusion box ids of the scene stimulus table, returns the index of
  a match, or else `-free`, where `free` is the last empty slot seen (16 when none). Callers treat
  a negative result as "absent, store at `-result`" (`SceneStimulus_AddExclusionRegionsFromScript`,
  0822BA10) and a non-negative one as "found here" (`SceneStimulus_RemoveExclusionRegionsFromScript`,
  0822BA58). Empty slots are handed out from 15 down; when slot 0 is the only empty one the result
  is `-0 = 0`, read as "found at 0", so the id is silently not added: the table holds 15 boxes,
  not 16. Because slot 0 stays 0, the `-16` path (a store one word past the 216-byte task, into
  the next heap block) cannot happen.
* **GBA (verified, partly).** `auto/staged-scene-stimulus` adds 42617 and 42618 (procedures
  5753/5775's ids): they land in slots 15 and 14 on both engines. The 15-entry limit is inferred
  from the code, not run.
* **Reachable.** Unknown: shipped scripts add one id per call (procedures 5753 and 5775); whether
  any room ever accumulates 15 is not established. **Potential.** None known (a sixteenth
  exclusion box would be ignored).

### L4. `SlidingDoors_ScriptDeactivate` (0801E820): a weight switch tapped once latches its shutter open

* **Code.** Scene 3141 (story 48, Otenko: "A weight switch...") puts lift shutter 0xa31e on
  CD23, the only way on to 3148, and a release-type floor switch in a one-cell alcove (cell 6,6).
  The press handler (proc 3145) on the first press does not raise the shutter: it schedules a
  camera event (GCL Script_ScheduleOnce, delay 2: `begin_event`, pan, then
  `SlidingDoors_ScriptActivate` about 92 frames after the press, then area flag 1 bit 6). The
  release handler (proc 3146) calls `SlidingDoors_ScriptDeactivate`, which starts lowering only a
  slot whose variant is 0 (raised idle) or 2 (raising). A lift shutter that has not started to
  rise is variant 1 (`SlidingDoors_InitLiftPlacement` 0801F058), so a release before the event's
  activate step does nothing, and the event then raises the shutter with no release left to lower
  it. The authors evidently meant the shutter to be open only while a weight rests on the switch.
* **GBA (verified).** `begin_event` freezes Django two frames after the press, so the release has
  to come within a frame: run onto the edge of the switch square and reverse. The Autopilot's
  blank-save movie t77 does this by accident at frame 206,239 (one frame on the switch, shutter
  cell open at 206,358, through CD23 at 207,570 with the switch empty); the continuous pilot does
  it on purpose (`tools/pilot/tactics/switch-latch.mjs`, segment story-49 in
  `notes/pilot-continuous_2026-12-06.md`), replayed on the ROM.
* **Trigger.** First visit at story 48, first press only (later presses find r700[0xf0] = 5 and
  activate at once, and their release lowers the shutter). Step on the switch from cell (6,7) and
  off on the next frame.
* **Reachable.** Yes. **Potential.** Skips the weight puzzle; no other effect seen.

### L5. `Solar_OnTimerInterrupt` (08243D28): the sensor handler interrupts itself

* **Code.** The timer 3 handler clocks the light sensor once per call: it writes the GPIO
  shadow (the clock bit), toggles it, and counts calls; the measurement is the count when the
  sensor's output goes high, halved. It loads globals into registers and stores them back. IntrMain
  lets timer 3 interrupt its own handler, so when another interrupt (the VCount handler with
  SoundMain, mostly) delays a call until the timer overflows again, the next call runs inside
  it. The outer call then finishes with stale values: if the nest comes after its GPIO write, the
  inner call writes the same clock level again and the two toggles cancel, so one rising clock
  edge is lost while the counter still counts two; at other points one toggle or one counter
  increment is lost.
* **GBA (verified in mGBA).** `solar-sensor-midroom` (5,908 polls): 145 of 124,953 handler calls
  run nested. The source port running the same calls one after another (no nesting) reads a
  measurement 1-2 apart and a sun intensity (`gGameState+0x874`) 1-2 apart at 205 polls; with the
  nest points replayed it agrees at every poll. The sun level (0-10) never differed.
* **Trigger.** Any play with the sensor measuring (sound playing makes the VCount handler long).
* **Reachable.** Yes, in every measurement, about once per thousand calls. **Potential.** None:
  the reading wobbles by one or two units. Source: `notes/port-differences-7_2026-12-06.md`
  section 2.

### L6. `SceneHud_BeginRandomActionReturn` (0816DC78): the stick shown is not the stick kept

* **Code.** Eating an ice pop (GariGari Soda 10 or Cola 11, item action kind 16) from the pause
  item page ends here. It calls `Inventory_RollIcePopStick` (0822D210: Winner Stick 31 when
  `RANDOM_NEXT() % 100 < 2`, else 30) twice: the first result picks the sprite that flies back
  into the bag slot (`Selection_GetDisplayFrame`), the second is what `Inventory_SetItemId`
  stores. The authors evidently meant one draw.
* **GBA (inferred).** The two draws agree on about 96 eats in 100; about 2 in 100 show a Winner
  Stick and leave a plain stick, and about 2 in 100 the reverse. The chance to win is still 2%.
  The recipe below runs the code (stick 30 kept) but did not read the shown sprite.
* **Trigger.** Eat an ice pop while life is below its maximum (use condition 2).
* **Reachable.** Yes: `pilot-white-forest-garigari-soda` (notes/staged-frontier-11_2026-12-07.md).
  **Potential.** None: cosmetic, the bag holds the second draw.
### L7. `TetherActor_UpdateFollowingState` (0804BB30): the coffin's distance from home compares x with z

* **Code.** A coffin that a script has just placed or reset (`TetherActor_ResetInteraction`
  sets `interactionReset`) has a home point (`interactionTarget`, from the script's keyword
  0x70). While Django pulls it, `TetherActor_UpdateFollowingState` clears `interactionReset`
  once the coffin is more than 256 units from home: `abs(x - home.x) > 256 || abs(x - home.z) >
  256`. The second term should use z. Only with `interactionReset` clear does a coffin left on the
  floor count down (`TetherActor_UpdateInteractionValue`, `currentValue` from kind x 120 frames,
  1200 for the Count's); at zero it crawls back home (`TetherActor_SelectInteractionState`,
  states 3 and 4). The matched C keeps the original's operand (comment in
  `src/objects/coffin/tether_actor.c`).
* **GBA (inferred).** The countdown starts as soon as the coffin's x is more than 256 from its
  home's z, which can be on the first frame of a pull with no movement at all; and a coffin
  pulled only along z from a home with x close to z never starts it. Not yet measured on screen.
* **Trigger.** Any coffin escort (the Count's at story 55 to 57, 3238 to 3192, in the continuous
  pilot; `tools/pilot/tactics/carry.mjs`): pull it, let go, and watch `currentValue`.
* **Reachable.** Yes. **Potential.** Low: a coffin dragged north or south from a home on the
  x = z diagonal could be left indefinitely without crawling home; elsewhere it starts early.

### L8. `SceneCharacter_CommandFromScript` (081CE6DC): behavior 2 falls into behavior 4

* **Code.** The script's `i` keyword picks the starting state. Case 2 marks the character
  controlled and selects either the path node's state (idle update, state 2) or state 6 (configured
  animation, state 7), but has no `break`, so case 4 runs next and selects state 6 / 7 again.
  Its sibling `SceneCharacter_PlaceFromScript` has the same case with the `break`. The matched C
  keeps the fall-through (comment in the source).
* **GBA (inferred).** A character created by command with `-i 2` and a route never starts on its
  path node's state; it plays its configured animation instead. Not yet measured on screen.
* **Trigger.** A script that creates a story character by command with `-i 2`; which shipped
  scripts do this is not checked.
* **Reachable.** Unknown. **Potential.** Low.

### L9. `FloatingItemEffect_Spawn` (08017044): reusing a slot clears the wrong active bit

* **Code.** With a nonzero id, the slot search stops at a free slot whose key equals the new key
  (an earlier effect from the same source), resets it, and clears `1 << item` (the second
  argument, `lsls r1, r5` at 080170B8) from the manager's active mask instead of `1 << slot`. The
  slot's own bit is already clear (the search takes only free slots), so the statement does nothing
  for the slot and may clear another slot's bit.
* **GBA (inferred).** When the second argument is below 8 and that slot holds a live effect, the
  live effect stops updating and its slot counts as free; a value of
  32 or more shifts to 0 and changes nothing.
* **Trigger.** A source spawning a second floating effect after its first one finished, with a
  matching slot free (item containers pass the container as the id). Not measured.
* **Reachable.** Unknown. **Potential.** None known: cosmetic.

### L10. `SceneActorControl_TryActivateNearby` (080674F0): a coffin can never take a control slot

* **Code.** After the player test, a slot near a coffin in state 1 is handed to the coffin
  (`TetherActor_SetParameter(slot->index)`, slot flag 0x40, sound 0x115) only when
  `TetherActor_GetParameter() < -1`. The coffin's parameter is -1 from creation
  (`TetherActor_InitializeFromScript`) and is otherwise set only by this
  call and by `SceneActorControl_ClearUnusedParameters` (to -1), and `TetherActor_GetParameter`
  returns -1 without a coffin; so the test never holds. The ROM has the same compare (`movs r1, #1;
  rsbs r1, r1; cmp r0, r1; bge`): the intended test was probably `== -1` or `< 0`.
* **GBA (inferred).** The branch never runs. With it, the coffin's following state
  (`TetherActor_UpdateFollowingState`, 0804BB30, which needs a parameter of 0 or more) never calls
  `TetherActor_LimitPlayerDistance`, so `TetherActor_BlockPlayerAcrossTerrain` (0804B6A4) is left
  with the Pile Driver drag (coffin state 17) as its only route.
* **Trigger.** None in shipped play. **Reachable.** No (inferred from the code and the ROM's
  writers of the parameter). **Potential.** None: a feature that never switches on.
* **Reviewed (ledger 16, independent read).** Confirmed. The parameter is the s16 at coffin +0x408
  (`ldrsh`); its only writers are the -1 in `TetherActor_InitializeFromScript` (the coffin's only
  initializer), the dead `SetParameter(slot->index)` above (slot indices 0-7) and
  `ClearUnusedParameters(-1)`; no script value reaches it. `TetherActor_UpdateFollowingState`
  itself runs (state table entry); only its `parameter >= 0` branch is dead. The spider's
  `SceneActorPlacement_UpdateTetherTimer` reads the same parameter with `!= -1`, which supports
  `== -1` as the intended test here.

### L11. `Bee_BuildMovementCurve` (0809345C) and `Ghost_BuildMovementCurve` (08098344): the Z tangent also offsets X

* **Code.** Both `src/monsters/bee.c` and `src/monsters/ghost.c` build a curve
  from the actor's position, a destination and saved motion. They load both x
  and z motion, then compute a tangent term from z alone and add it to all
  three components. The other motion term multiplies x motion by a component
  of the zero-filled `acc`, so it contributes nothing. The horizontal route
  therefore gains an x offset from z motion and loses the x-motion tangent.
* **GBA (ROM instructions).** In both builders, the multiply at function +0x100
  takes the scaled z motion. The same product in r5 is added to the x, y and z
  calculations at +0x124, +0x166 and +0x1A0. For a Bee with saved motion
  (0, 0, 32) the tangent alone adds 64 position units to x at the midpoint,
  before the final fixed-point truncation. The waypoint followers use x and z
  and the exact endpoint is still written.
* **Reachable (inferred).** Shipped GCL creates Bees with E131 (procedures
  1557–1559) and Ghosts with CCD3. The wander followers save their planar
  movement while advancing toward waypoints and build another curve without
  a zero-motion precondition. The ledger records both builders in ordinary
  play, including `auto/pilot-continuous`. No replay was sampled at the malformed
  waypoint itself.
* **Third copy (bugs10).** `RouteSpriteActor_PlanWanderPath` (0806D438,
  `src/scene/actor/route_sprite_actor/`), the wander path of the Count's route projectiles
  (`RouteSpriteActor_Create`, called only from `CountMove_RouteShot`), builds
  its 12 waypoints with the same curve: in the ROM loop the product at +0x220 (`h10 * tz`, tz =
  `target.z << 7`) and the unscaled `t3 - t2` at [sp+0x48] are added to x, y and z (+0x244/+0x248,
  +0x286/+0x28A, +0x2C0/+0x2C4), and tx multiplies the zero-filled start offset (+0x236). Its
  tangent is a radius-24 vector at a random angle (`RouteSpriteActor_TickWandering`), so near
  t = 1/3 x carries up to about 455 units of z's tangent and lacks up to 455 of its own.
  **Reachable: yes, only in Crossover Battle 2** (bugs11). The attack is the Count's action 20,
  entered from phase 15, which `Count_SelectAttack` picks for step value 5; only
  the kind-3 step table holds a 5, and only GCL 1656 (the wireless crossover round, `-B 3`)
  creates a kind-3 Count. The story Counts are `-B 0` or `-B 1`, which is why the three Count
  replays above never enter the planner. Measured with
  `crossover-rfu-local-defeat` (modeled crossover peer; battery 0086, SHA-256 as the recipe):
  2 `RouteSpriteActor_Create` calls, 8 plans. A watch on the first plan (frame 4929, actor
  0x020121B4, tangent (-20, 0, 12), start (1735, 1047), end (2539, 2064)) logged all 12 waypoints;
  a model of the ROM formula reproduces each exactly, and the same Hermite curve with x's own
  tangent puts x 283, 471, 575, 611, 583, ... 27 units lower (z identical). The projectile's
  path bends the wrong way in x by up to 611 units in that plan.
* **Potential and port.** None known. Preserve the route drift for compatible
  replays. A gameplay fix should use each axis's own tangent.

### L12. `Ghost_UpdateFacingTrigger` (080997F8): an octant seam blocks dialogue

* **Code.** In `src/monsters/ghost.c`, the A-button interaction points the Ghost
  toward the player, quantizes both headings to octants, then rotates the Ghost's
  octant by four. The test accepts an absolute difference of at most one. It
  treats octants 7 and 0 as seven apart even though they share a boundary.
* **GBA (ROM instruction check).** At 080998B2–080998C2, the routine wraps the
  Ghost's rotated octant, subtracts the player's octant and takes the absolute
  value. The following compare branches past `Script_Call` for both seam pairs.
* **Reachable (inferred).** Scene 5279 calls 5271, which creates Johnny via
  procedure 1156 while `r708[0x154] < 3`. The CCD3 spawn sets `-d 5274,256` and
  requests scripted state 2, phase 0, behavior 0. At that state the Ghost's
  effect table dispatches the facing trigger. Terrain resource 0980 puts Johnny
  at (1792, 2176). For example, the nearby flat floor at (1760, 2240) gives
  squared range 5120 against the limit of 65536 and Ghost heading 82. Its
  opposite quantizes to 7. If Django faces 224 (octant 0) and presses A, the
  facing comparison rejects the interaction. Scene data and code establish
  the inputs. The missed interaction has no recorded replay.
* **Port and potential.** Preserve the linear octant comparison in a faithful
  port. Turning one octant can restore dialogue. No exploit is known.

### L13. `Spider_SelectRouteEntryAwayFromTarget` (080A4798): the scan sticks on the current waypoint

* **Code.** In `src/monsters/spider.c`, the scan looks for a waypoint on the
  side away from the target. When a candidate passes the direction test but
  has the current waypoint's x and z, `continue` advances the loop index and
  skips the pointer advance. Every remaining iteration tests that same point.
* **GBA (verified).** In the power-on `pilot-continuous` replay, a probe on
  harness frame 396,570 saw `Spider_ApproachRouteProbe` call the scan at
  position (2919, 2416). All five iterations checked waypoint 0 at
  (2944, 2432) and got a dot product of −266. At 080A4896, the equality
  branch bypasses the pointer step at 080A48A8. The scan then called
  `Spider_SelectRandomEntry`.
* **Reachable.** Yes, in room 3498. Path 1 in shipped terrain DE25 has a
  later waypoint at (3200, 1920). Its dot product with the sampled direction
  (−10, −1) is −2314, so the scan could have selected it had the pointer
  advanced. This is separate from the missing target described in N3.
* **Vorn (`Vorn_SelectRouteAwayFromTarget`, 080B1FA8).** The copy in
  `src/monsters/vorn/vorn_common.c` skips the `+0x120` pointer advance on
  the same equality branch. In the same ordinary movie on harness frames
  225,297 and 225,530, iterations 2–12 all compared waypoint `(896, 2176)`
  at pointer 02030760, then entered the random fallback at 080B20E2.
  Shipped terrain 6E11, loaded by procedure 3191, has this point at index 2
  on its 13-point path 3. On frame 225,297 the traced actor position was
  `(1342, 1438)` and the direction was `(8, −6)`. The omitted next point
  `(896, 1408)` has dot product −3388 and would have passed. It also passes
  on frame 225,530 with dot product −5809. A third stall on frame 225,776
  skipped the end of the same route, where no later point qualified for
  that frame's direction test.
* **Port and potential.** Preserve the random fallback and its RNG draw when
  the scan stalls. The wrong waypoint can change the Spider's movement.
  No exploit is known.

### L14. `Golem_UpdateChargeWindup` (080C6F58): charge dust moves along a fixed diagonal

* **Code.** In `src/monsters/golem/golem_main.c`, the charge windup draws a
  random heading for its dust burst. Both horizontal components use the
  sine-table entry a quarter turn ahead of that heading. The nominal
  dust velocity is always of the form `(v, 0, v)`.
* **GBA (ROM instruction check).** The table lookups at 080C7112 and
  080C7156 use the same index. Both components are scaled by 1/256 with
  truncation toward zero. The burst call at 080C71B6 receives that vector
  and a separate horizontal spread of 48 on each axis.
* **Reachable.** The ordinary `pilot-continuous` replay covers the windup.
  `Golem_ChargeOrApproach` installs this control with frame counter zero,
  and the burst emits on frame zero and every fourth frame thereafter.
  The component error affects the dust. The Golem's movement uses its
  own charge state.
* **Port and potential.** Preserve the equal nominal components and both
  random draws for faithful visuals and replay timing. No exploit is known.

### L15. `SceneActorControl_SelectBehaviorByTargetAngle` (080B6BA8): a compass bearing sets the attack cone

* **Code.** In `src/monsters/skeleton/skeleton_main.c`, the attack selector
  takes the shortest absolute angle between facing and the target. It
  compares that angle with the target's absolute map bearing at actor
  offset 0xE9. The configured targeting tolerance is the next byte,
  initialized by the second `-e` argument. The common targeting check
  uses that tolerance, and the Skeleton's category-specific attack checks
  use fixed limits of 12, 20 or 24.
* **GBA (verified).** In the power-on `pilot-continuous` replay, on
  harness frame 208,031 both the angle difference and the map bearing
  were 3 at 080B6C42. The game took the branch to the fallback at
  080B6C90, bypassing the category-specific checks. The same actor
  reached the basic Skeleton check on frame 208,073 with difference 6
  and bearing 16. A bearing of zero rules out the attack checks even
  at zero difference.
* **Reachable.** Yes. `SceneActorReaction_UpdateGate` can invoke the
  selector during ordinary pursuit. The replay shows the compass
  comparison rejecting differences within the basic Skeleton's 24-unit
  angle limit. The attack checks also depend on range and cooldown.
* **Port and potential.** Preserve the comparison with the bearing and
  the strict inequality for faithful combat timing. No exploit is known.

### L16. `SabataMove_Bitten` (0817E378) and `Sabata_UpdatePresentation` (0817F9C0): two updates spend the hit jitter timer

* **Code.** The hit-state update in `src/bosses/sabata/reactions.c` starts
  a six-tick jitter timer, draws a random offset and decrements the timer
  when nonzero. The presentation update in its namesake file checks and
  decrements the same timer after the state update in
  `Sabata_Update`.
* **GBA (ROM instruction check).** The reaction initializes actor +0x511
  to 6 at +0x38 and decrements it at +0x6A. Presentation decrements
  actor +0x511 at +0x278. On a frame that starts the hit jitter the value
  therefore goes 6 → 5 → 4. Later frames can spend two ticks whenever the
  hit state runs and the first decrement leaves a positive value.
* **Reachable (inferred).** `Sabata_OnDamage` installs the
  hit state for damage kind zero. The `pilot-sabata-dark-fang` replay
  covers `SabataMove_Bitten`, and the same actor update then runs
  presentation. The replay did not observe the timer or measure how
  many frames the jitter remained visible.
* **Port and potential.** Preserve both decrements and the original RNG
  draw in the hit state. The shortened timer affects visuals. No exploit
  is known.

### L17. `ActorMarker_InitMovingSprite` (081811F0): the defeat marker drops without its upward kick

* **Code.** In `src/monsters/armor/actor_marker.c`, the initializer
  clears all three velocity components of the facing marker. It sets
  one of the marker's horizontal components from the Armor's heading.
  The vertical value 30 lands on `looseParticles[1]`, a different
  particle. The facing marker starts with zero vertical velocity.
* **GBA (verified).** In the power-on `pilot-continuous` replay on
  harness frame 61,937, `Armor_UpdateDefeatSequence` called the
  initializer for actor 0200E3A4. The store at 0818126C wrote 30 to
  0200E76A (actor +0x3C6). `SceneParticle_UpdateBounce` then read zero
  vertical velocity for the facing marker at 0200E774 and applied
  gravity. The next update read −1. The trace had no further updates
  of the loose particle after the misplaced store.
* **Reachable.** The observed call occurs during the Bronze Armor's
  defeat in scene 2803. The other call, from
  `ActorController_UpdateBreakApartTransition`, uses the same initializer.
  Kinds 3, 5, 7, 9, 13 and 15 skip this marker setup.
* **Port and potential.** Preserve the zero initial vertical velocity
  and the separate write to the loose particle. The effect is cosmetic.

### L18. `Nidhoggr_CreateCutscene` (08197890): all three camera coordinates go to X

* **Code.** In `src/bosses/nidhoggr/large_scene_animation_controller.c`,
  `Nidhoggr_ReadOptions` reads an XY offset from `-c` or an XYZ camera
  position from `-f`. The cutscene constructor assigns each coordinate
  to `cameraPos.x`, then copies `cameraPos` to `cameraTarget`.
* **GBA (ROM instruction check).** The stores at +0x56, +0x5E and +0x66
  all use the pointer to actor +0x7290. Both camera vectors were cleared
  by `Nidhoggr_Init`. The resulting camera position and target are
  `(configured Z, 0, 0)`. With `-c` alone all three components stay zero.
* **Reachable.** Registry key 24E1 invokes this constructor in the deck
  arrival cutscene, as seen in `bank0044-nidhoggr-deck`. The only shipped
  24E1 command, in procedure 1686, omits both options, so all three coordinates
  are zero. The live fight uses a different constructor, through key B06E.
* **Port and potential.** Preserve the shipped initialization. The
  overwritten coordinates matter only if a modified script supplies them.

### L19. `Nidhoggr_UpdateOneShotAnimation15` (0819272C): a flyby effect uses the other row's foreground sequence

* **Code.** In `src/bosses/nidhoggr/large_scene_animation_controller.c`,
  `Nidhoggr_SelectRandomPart22Animation` can choose row 22 state 0x42
  while the actor uses background mode 1. This state plays sequence
  0x15. The neighboring states 0x41 and 0x43 play 0x37 and 0x39.
  Row 23's foreground choice for the same random index already plays 0x15.
* **GBA (verified).** A raw save-0045 run with the
  `pilot-nidhoggr-deck-flyby` inputs logged six calls from r14
  081932CF to the sequence setter at 08192768 with row 22 and sequence
  0x15. The first was at harness frame 5644. Resource CB05/546B assigns
  frames 80–82 to sequence 0x15 and frames 159–161 to 0x38. Both sets
  have three one-tick keys, but the latter three pieces sit 240 sprite
  coordinate units to the right at the same Y positions.
* **Reachable.** The ordinary deck fight enters background mode during
  the flyby. A partially damaged weak point enables the random row 22
  effect. The replay used a checksummed stock battery and controller
  input, with no stage commands. The on-screen appearance was not recorded.
* **Port and potential.** Preserve sequence 0x15 and its key timing for
  this state. The choice affects the rendered effect.

### L20. `Math_ClampShortArrayAroundCenters` (0819B410): it reads centers for both bounds

* **Code.** `src/bosses/hresvelgr/Math_ClampShortArrayAroundCenters.c`
  sets both the center and the deviation iterator from the `centers`
  argument. For a positive center `c` the effective bounds are 0 and
  `2*c`, independent of the caller's `ranges` argument. For example,
  a value of −5, center 10 and range 2 yield 0 instead of 8.
* **GBA (ROM instruction check).** The prologue copies r1 to r6 and r7
  and uses r3 for the element count. The `ldrsh` instructions at +0x12
  and +0x16 read both operands from the copied center pointer. The
  incoming range pointer in r2 has already been overwritten.
* **Reachable.** The helper has no source caller, ROM branch reference
  or ROM word with its ARM or Thumb entry address. It does not run in
  the shipped game.
* **Port and potential.** A compatibility implementation of the
  dormant helper should preserve the two reads from `centers`.

### L21. `HresvelgrEffectPool_UpdateEntry` (081A39E0): the homing turn loses one unit before scaling

* **Code.** `src/bosses/hresvelgr/HresvelgrEffectPool_UpdateEntry.c`
  reduces the bearing difference modulo 256. On the negative-turn
  side it takes `255 - diff` as the magnitude before right shifting.
  The shortest turn has magnitude `256 - diff`. At a shift of two,
  a four-unit negative difference is reduced to three and produces
  no turn. The corresponding positive difference turns one unit.
* **GBA (verified).** The ROM subtracts from 255 at +0x48. In a stock
  save-0023 replay with `pilot-hresvelgr-full-battle` inputs, harness
  frame 5071 used heading 65, negative-turn magnitude 3 and shift 2.
  The heading store kept 65. The encoded target bearing was 61,
  which would produce heading 64 with a symmetric turn. Ten of 328
  sampled homing updates changed by one unit in this comparison.
* **Reachable.** The homing shot used this turn during the ordinary
  fight in scene 3588. The probe measured headings. A change to the
  hit or dodge outcome was not measured.
* **Port and potential.** Preserve the subtracted unit and subsequent
  truncation for the shipped trajectories.

### L22. `Hresvelgr_EmitImpactExplosions` (081A4AB4): the offset mask confines the Z scatter

* **Code.** `src/bosses/hresvelgr/Hresvelgr_EmitImpactExplosions.c`
  emits a central explosion and seven offset explosions. X uses
  `(sample >> 3) % 512 - 256`, spanning −256 through 255. Z instead
  uses `(sample >> 3) & 512` before subtracting 256, selecting only
  −256 or +256.
* **GBA (verified).** At +0x68 the ROM masks with 0x200. In the
  stock save-0023 replay with `pilot-hresvelgr-full-battle` inputs,
  the first impact at harness frame 4371 produced X offsets 159, −36,
  190, −252, 110, 187 and −83. All seven used Z offset −256. All
  147 offset explosions across the 21 sampled impacts used that Z offset.
* **Reachable.** `Hresvelgr_UpdateFallingProjectile` calls this burst
  when a projectile hits terrain in the ordinary fight in scene 3588.
  The trace measured the offset arithmetic before the explosion call.
* **Port and potential.** Preserve the bit test, both random draws and
  the resulting blast placements. Any effect on dodging is unverified.

### L23. `VanargandAttack_PickFromRow` (081A7C10): the fallback leaves an already selected entry as next

* **Code.** In `src/bosses/vanargand/VanargandAttack_PickFromRow.c`,
  the normal scan advances the cursor after reading each table entry.
  If the row ends in a zero entry, the function resets the cursor,
  updates the pair state and reads the new row's first transition.
  This fallback leaves the cursor at zero. The caller applies the
  fallback transition just as it applies a normal selection.
* **GBA (verified).** The ROM resets the cursor at +0x50 and stores
  the fallback transition at +0x74 without another cursor write.
  In a stock save-0070 replay with `pilot-vanargand-defeat` inputs,
  frame 5108 exhausted row 12 and selected transition 1 from row 0.
  At frame 5457 the same actor selected transition 1 from row 0,
  column 0, again. The trace recorded seven consecutive duplicate
  selections after ten fallback reads.
* **Reachable.** The observed selections occur during the ordinary
  fight in scene 6165. The repeated value is a transition ID. The
  resulting animation can also depend on the health band and the
  number of active halves.
* **Port and potential.** Preserve the unadvanced cursor and the
  resulting selection order. No exploit is known.

### L24. `Vanargand_UpdateChargeBeam` (081ABA64): a finished charge runs the debug-position update

* **Code.** In `src/bosses/vanargand/Vanargand_UpdateChargeBeam.c`,
  the last charge phase sets the finished flag and resets its local
  phase to zero. Phase zero runs `Vanargand_NudgeWorldPositionWithA`
  before checking for debug input. That helper projects and unprojects
  the position through integer screen coordinates even when no nudge
  is requested.
* **GBA (verified).** A stock save-0070 ROM replay with
  `pilot-vanargand-defeat` inputs reached the completion at 081AC92E
  on harness frames 2953, 7092 and 12758. Each next frame reached the
  debug call at 081ABB24 before a new animation replaced the callback.
  On frame 2954 the helper changed `(550, 768, 878)` to `(549, 768, 869)`.
  The debug key check read zero on all three visits.
* **Reachable.** These are ordinary completed charges in scene 6165.
  The position writes occur without entering the debug-key branch.
  The effect of pressing the debug key during the window was not tested.
* **Port and potential.** Preserve the extra position update for
  replay accuracy. No exploit is known.

### L25. `Vanargand_UpdatePartLeap` (081B4DA4): the descent reports completion before landing

* **Code.** In `src/bosses/vanargand/vanargand_parts.c`, phase 0
  raises a part and phase 1 moves it back to terrain height. Phase 1
  sets phase 2 on landing but falls through to phase 2 on every update.
  The fallthrough suppresses the shadow and marks the part finished
  while the descent is still active.
* **GBA (verified).** At +0x340 a track that is still active branches
  directly to the completion block at +0x362. In a stock save-0070
  replay with `pilot-vanargand-defeat` inputs, both parts wrote 1 to
  their finished bytes at 081B511C on harness frame 20418. Both tracks
  had status 1 (moving). The parent's completion test at 081AB6E2
  returned 1 that frame. Frame 20419 still had two moving tracks when
  the parent requested action 0x18 for the flash.
* **Reachable.** The ordinary defeat sequence in scene 6165 requests
  the leap for both living parts. The trace saw two descent updates
  per part and neither reached the landing branch before the flash.
* **Port and potential.** Preserve the fallthrough and the early flash
  for the shipped defeat timing. No exploit is known.

### L26. `SpriteTrail_InitPassiveCollider` (081F2838): all three spawn coordinates come from X

* **Code.** In `src/bosses/vanargand/SpriteTrail_InitRenderCollider.c`,
  the passive collider initializer takes all three coordinates from the
  trail's X. The active collider initializer reads each axis, and
  `SpriteTrail_UpdateLaunch` updates both colliders from the actual
  position on the next trail update.
* **GBA (verified).** The ROM reads only X at +0x10 and stores that
  converted halfword in all three stack slots. In the stock save-0071
  replay with `reachability-vanargand-head-sprite-trail` inputs, the
  first spawn at harness frame 7365 used world position
  `(17363, -64, 28)` and passive collider position `(17363, 17363, 17363)`.
  All five measured launches copied X this way.
* **Reachable.** The ordinary head chase in scene 6322 spawned these
  trailing projectiles. The incorrect position was present at the
  next input poll, before the trail update. No changed contact was measured.
* **Port and potential.** Preserve the initial collider coordinates
  and their replacement on the first trail update for replay accuracy.

### L27. `SpriteTrail_InitPassiveCollider` (081F2838): the recycled collider is registered again

* **Code.** In `src/bosses/vanargand/SpriteTrail_InitRenderCollider.c`,
  both trail constructors initialize and insert the slot's passive
  collider. `SpriteTrail_InitializeEntry` already inserted it when
  the pool was created. Expiry disables the collider and frees the
  pool slot, leaving the passive list link in place. A later spawn
  allocates another link. The scheduler counts links toward its
  per-bucket update quota and stores state in the shared collider.
* **GBA (verified).** At +0x6A the initializer resets the entry and
  +0x70 calls `SpatialIndex_InsertEntry`, which allocates a fresh
  link. The stock save-0071 replay with
  `reachability-vanargand-head-sprite-trail` inputs reused the same
  collider at 0200D38C five times. At harness frame 7650 six links
  still pointed to it, spread across buckets 0, 4 and 5. The
  cell at bucket 5 had five passive links, three for this collider.
* **Reachable.** The duplicate links persist during ordinary combat
  in scene 6322. This run ended in the chase. It did not measure a
  contact change or a read after the pool was freed.
* **Port and potential.** Preserve the duplicate links and occupancy
  effects for replay fidelity. A robust native index should track
  each live collider's registration and remove it on destruction.

### L28. `Statue_InitializeFromScript` (08204230): a Statue spawned destroyed keeps attacking

* **Code.** `src/monsters/statue/Statue_InitializeFromScript.c`: a negative `-l` health sets
  `initialDead`; the initializer then sets `dead`, picks the wrecked sequence 1 and skips the
  collider and terrain cell, but it installs `Statue_UpdateAttack` (08203CA0) as the update
  either way. `Statue_UpdateDamageState` (08203DF4) runs `update` every frame whether or not the
  Statue is dead, and `Statue_UpdateAttack` has no dead test, so `Statue_SpawnProjectile`
  (08203B54) fires on the `-r` schedule. Every sibling with the same `initialDead` field switches
  to its defeat state instead: `AxeArmor_InitializeFromScript` (0820539C, `AxeArmor_UpdateDeath`),
  `MuspellHead_InitializeFromScript` (0820212C), `VulcanCannon_InitializeFromScript` (08207A00),
  `GarmrStatue_InitializeFromScript` (08208BE4), `PoisonHand_InitializeFromScript` (0820E724),
  `PlasmaCannon_InitializeFromScript` (0820F830), `WindCannon_CreateFromScript` (0820A5CC),
  `Popbud_InitFromScript` (08210654), `DragonPuppy_InitializeFromScript` (0820B7E0).
* **GBA (inferred from the matched C).** The wrecked Statue sprite stays on screen with no
  collider, and its projectiles (graphics 0x7E7C, sound 0x515) are fired from it with the
  scripted attack values; they can hit the player. It cannot be damaged.
* **Trigger.** The Statue spawner, procedure 1590 (procedure numbers here are call ids), passes
  `-l -1` when procedure 1212 returns 1: challenge mode 0 is on (`r708[0x6e.2]` bit 0, tested by
  procedure 1200) and this placement's bit in the 256-bit array at `r708[0x256]` is set. The bit
  index is `r700[0xf4] + r700[0xef]`: procedure 1204 (`proc_1204 ROOM`) sets `r700[0xf4]` to the
  room's first placement number from the run's persistent room list, and procedure 1206 counts
  placements up from there, so a placement keeps its number when its room is entered again.
  The defeat script `-D 0x4BA` (procedure 1210) sets the bit and counts the kill. So, by design,
  an enemy cleared during a challenge run comes back as a wreck when its room is re-entered; the
  same `-l -1` path serves the nine siblings above, which handle it. Mode 0 is the first entry
  of the challenge menu (`chara 44BC`, `ChallengeMenu`, procedures 2580-2584, `-e 0xa1b..0xa1e`):
  procedure 2588 sets it and warps to appearance points 125-129; procedure 1193 clears the
  array at the start of a run; procedure 585 clears the mode (from 1214 after the result and
  1014).
* **Reachable.** No (inferred from the scripts; not run). The rooms that run procedure 1204 (89
  callers, the challenge courses) reach procedure 1211 with enemy kinds that include 52 and
  55-57, 59-62 but never 51 (the Statue), and none reaches procedure 1590. The four Statue
  placements (procedure 1589, called from scenes 3182, 5148, 5297 and 5836) are in story rooms
  that never run procedure 1204, outside the challenge. So no shipped placement spawns a Statue
  with `-l -1`.
* **Port and potential.** None in shipped play. A wrecked turret that still shoots and cannot be
  hit would appear only if a challenge course placed a Statue. A fixed port installs
  `Statue_UpdateDeath` (08203D6C) for `initialDead`, as the siblings do.

### L29. `ProjectileEmitter_UpdateAttack` (08210180): the Popbud's middle pulse speed is unreachable

* **Code.** `src/monsters/popbud/ProjectileEmitter_UpdateAttack.c` (the Popbud's armed state)
  sets the sequence speed from `remaining = near - distance` and `span = near - far`:
  `remaining > span * 9 / 16` gives 0x20 (fastest), else `remaining < span * 3 / 4` gives 0x80,
  else 0x40. For a positive span every `remaining` that fails the first test is at most
  `9/16 span`, below `3/4 span`, so the 0x40 arm never runs: the thresholds are in the wrong
  order (a three-step ramp needs the larger fraction first).
* **GBA (inferred from the matched C).** The bud pulses at 0x20 when the player is inside the
  inner 7/16 of the ring and at 0x80 elsewhere; the middle speed 0x40 is never selected.
* **Reachable.** Yes. The only shipped spawner (procedure 1598, called only by 1597, from
  procedures 3399, 3451 and 3605) passes `-r 512,256`, and the defaults are 768 and 256: both give a positive span. The middle arm is
  reachable only with `far > near`, which no script sends.
* **Port and potential.** None: animation speed only. Keep the two-step behavior for fidelity.

### L30. `AxeArmor_UpdateAttackTiming` (08204D84): without a schedule the Axe Armor never throws

* **Code.** `src/monsters/axe_armor/AxeArmor_UpdateAttackTiming.c`: with an `-r` schedule the
  attack branch restarts sequence 3, sets `countdown = 80`, resets `timer` and switches to
  `AxeArmor_UpdateCountdown` (08204E5C), which throws at `countdown == 40`. The periodic branch
  (no schedule, every `interval` frames) restarts sequence 3 and switches state but sets neither
  `countdown` nor `timer`. `countdown` is then 0 (never written before, or run down by the last
  attack), so the countdown state returns to idle on its first frame without calling
  `AxeArmor_FireProjectile` (08204C3C).
* **GBA (inferred from the matched C).** An Axe Armor without `-r` shows one frame of the attack
  sequence every `interval` frames and never throws its axe.
* **Reachable.** No: both shipped `chara 0xD459` sites (spawner procedure 1593) pass
  `-r arg5`, and both its callers (1591, 1592) pass the value list `text#1564`.
* **Port and potential.** None in shipped play. A fixed port sets `countdown = 80` in both
  branches.

### L31. `AnimatedHazard_WaitForPlayer` (08012138) and `AnimatedHazard_EmitWarning` (080121C4): the hazard timer advances twice per frame

* **Code.** `src/objects/hazards/animated_hazard.c`: `AnimatedHazard_Update` (080125FC) calls
  the state's callback and then does `p->timer += 1` for every state. Two callbacks also
  increment the same timer themselves: the proximity wait (`++p->timer > p->duration`) and the
  warning (`++p->timer > 89`). The hold state (`AnimatedHazard_AnimateHold`) compares
  `p->timer >= p->hold` without its own increment, so only these two count at double speed.
* **GBA (ROM instruction check).** `AnimatedHazard_Update` +0x14..+0x18 loads, increments and
  stores hazard +0x8 after `sub_08249240` (the `bx r2` dispatcher); `WaitForPlayer` +0x30..+0x34
  and `EmitWarning` +0x42..+0x46 increment the same word. The warning sees only even timer
  values: its bursts (cases 0, 24, 48) fire on frames 0, 12 and 24, and the attack starts on
  frame 45 rather than 90. The proximity mine fires after `duration / 2` frames when the player
  stays away (Sabata's `delay 800`: 400 frames).
* **Reachable.** Yes (verified for the warning). `AnimatedHazard_Create` (warning state) is
  called by the Count boss (`CountMove_HazardAttack`, `CountMove_ImpactHazard`)
  and `PileDriver_TickHazardSpawner` (the Count's purification only: the other vampires'
  pile drivers schedule other actions, `PileDriver_InitScheduledAction`);
  `AnimatedHazard_CreateProximity` by Sabata's combat state (`combat_states.c`, delay 800) and
  `ProximityVolume_Update` (delay 8). Measured (bugs5): replay of
  `tools/portcov/recipes/count-3247-bat-curtains.json` (checkpoint 0013) with harness probes on
  `AnimatedHazard_Create`, `AnimatedHazard_SetState`, `AnimatedHazard_EmitWarning`,
  `AnimatedHazard_AnimateHold` and `AnimatedHazard_Update`: the Count drops 4 hazards (video
  frames 8081-8138, hold 60); each gets exactly 46 `EmitWarning` calls before `SetState(3)`,
  against 90 with one increment, while each gets exactly 60 `AnimateHold` calls for its hold of
  60 (the singly counted state, the control). Proximity mine (bugs6): replays of
  `pilot-sabata-ice-lanes`, `pilot-sabata-orb-volleys` and `pilot-sabata-defeat` (checkpoint
  0033) lay 6 mines each (`SabataStep_LayHazards`, delay 800, hold 60); a probe after the
  increment in `WaitForPlayer` (+0x38, 08012170) reads timer values 1, 3, 5, ... against the duration 800,
  so the mine's counter also steps by two. No mine reached its timeout: Sabata sets all of them off
  with `AnimatedHazardManager_RetractAll` (08012A88) when she picks her next action (at most 101
  updates, timer 203, in these replays), so whether the halved 400-frame timeout ever decides a
  mine in play is unknown. The proximity volume's mine (delay 8) was not reached.
* **Intended?** The code's own constants say 90: the bursts at 0, 24 and 48 inside a 60-tick
  window are spaced for a counter that steps by one (with the double step they land on updates
  0, 12 and 24 and the window ends at update 30), and the hold state beside it counts once.
* **Port and potential.** Timing only: the shipped game was tuned against the doubled rate, so a
  port keeps both increments. No exploit known.

### L32. `Projectile_AdjustHeading` (081FD4C0), `MotionPool_AdjustHeading` (08045984) and `OrbitEffect_AdjustHeading` (081FD664): a homing turn that never settles

* **Code.** `src/effects/projectiles/projectile/scene_projectile_config.c`,
  `src/scene/actor/actor_pool/pooled_motion.c` and
  `src/effects/orbits/orbit_effect/OrbitEffect_AdjustHeading.c` (its far branch): with
  `delta = desired - current` (s8) and `step = turnSpeed`, the turn is `delta > step` ->
  `current + step`, `delta < step` -> `current - step`, else (only `delta == step`) snap to
  `desired`. The second test was plainly meant as `delta < -step`: as written every error below
  `+step`, including 0 and small positive ones, turns the heading by `-step`.
* **GBA (ROM instruction check).** `Projectile_AdjustHeading` +0x44..+0x5E (the same at
  `MotionPool_AdjustHeading` +0x48..+0x62): `ldrb r3, [r4, #7]` and `ldrsb r1, [r4, #7]` load the
  turn speed, `cmp r0, r1; ble` then `cmp r0, r1; bge` against the same `r1`; no negation.
  `OrbitEffect_AdjustHeading` +0x74..+0x82: `ldrb r0, [r5, #0xc]`, `cmp r1, r0; ble`, `cmp r1, r0;
  bge`. Near its target the heading alternates instead of settling: delta 0 or any error inside
  `(-step, step)` turns by `-step`, the next update turns back by `+step` (or snaps when the error is
  exactly `step`). The projectile's step is not constant: `SceneProjectile_UpdatePulse`
  (081FC6BC), the homing shots' update, divides it by 4 at age 1 (minimum 1), multiplies it by 4 at
  age 30 and halves it at ages 90 and 120, and calls the turn on even ages only.
* **Reachable.** Yes (verified, bugs6). Replay of `tools/portcov/recipes/ratatosk-defeat.json`
  (checkpoint 0065) with a harness probe on the compare (+0x4A, 081FD50A: r0 error, r1 step, r2
  heading, r6 desired): 17 homing shots, all from `Ratatosk_UpdateHomingShot` (081F467C, step 4),
  1270 turns, 15 with the error inside `(-step, step)`. Two stretches show the oscillation: at
  video frames 4781-4793 (step 2) the heading goes 61, 63, 61, 63 with the target at 64 (it
  never reaches it), at 4803-4815 and 6046-6074 (step 1) it alternates between the target and one
  unit below. `pilot-ratatosk-full-battle` (one shot, 90 turns) enters the window once (error 0 at
  frame 2922, turned by -1). Most turns have a large error because the shot flies past the
  player, so the jitter is short-lived: at most `step` units (2.8 degrees at step 2) to the
  `-step` side. `Ratatosk_FireTrackingShot` (step 1) and the sun-orb link shots in
  `src/effects/link_effect.c` (step 4) were not seen in the two replays. `OrbitEffect_AdjustHeading`
  runs in the same Ratatosk replay (Ratatosk's orbit volley, 15 far-branch turns, none inside the
  window). The `MotionPool` copy is reached only from 2D87's dead controller (D10 addendum).
* **Port and potential.** A wobble of one or two turn steps; the shipped tuning includes it, so a
  port keeps the comparison. No exploit known.

### L33. `Packet_QueueFromScript` (0802E3BC): the page-full test reads the wrong word

* **Code.** `src/npc/manager/scene_actor_animation.c`: script command DDD0 refuses a packet when
  `count[count[buffer]] >= 8`; it was meant to test `count[buffer]`. `count` is `u32[2]` at
  manager +0x2C, followed by `packets[2][8]` at +0x34.
* **GBA (ROM instruction check).** +0x0A..+0x1E: `ldr r3, [r6, #0x28]` (buffer), load
  `count[buffer]` into r2, then `ldr r0, [r1 + r2*4]` and `cmp r0, #7`. With 0 or 1 packets
  queued the test reads one of the two counts (both small, so it passes). With 2 it reads
  `count[2]`, the first word of `packets[0][0]`: `id | kind << 16`. Shipped packets have kind 2,
  4 or 5 (the 50 `command 0xddd0`; the one pass-through, procedure 1679, gets 5), so once page
  0's first slot has ever held one, the word is at least 0x20000 and the third packet of a frame is refused (`return -1`, nothing sent). The
  page holds 2 packets a frame, not 8. (`SceneActorManager_Update` flips `buffer` and clears its
  count each frame.)
* **Reachable.** Unknown; no case found. Statically (bugs6: every procedure's call tree followed,
  branches taking the larger side, scheduled `-e` bodies counted apart), no procedure sends more
  than two DDD0 in one run: procedure 2266 (Kuro, `-a 40` then `-a 3`, also reached from 2235 and
  2236), 6591 (the Vanargand head: procedure 1679 then `-a 63` when the appearance point is 48)
  and procedure 1151's scheduled pairs (`-t 60`, `-t 186`: different frames). Three in a frame
  would need two script threads (or scheduled bodies) to send in the same frame. Measured (bugs6,
  harness probe on the test, 0802E3DA): 22 replays of NPC, Otenko, Kuro, Nidhoggr and Vanargand
  recipes queue 2 packets in all (`san-miguel-kuro-conversation`, `san-miguel-kuro-pile-parts`,
  one each, count 0). A dropped packet would lose an NPC command.
* **Port and potential.** A port should keep the cap of two to stay faithful; none known.

### L34. `Actor_SetMirroredEightWayAnimation` (0802DC18): the keyframe branch scales the actor's facing, not the frame

* **Code.** `src/npc/manager/scene_actor_animation.c`: for a drawable that is not a sequence
  (`kind != 1`, the keyframe models) it mirrors `facing8` into `direction` and then writes
  `actor->facing8 = actor->facing8 * stride`; its pooled-actor twin
  `Actor_SetFacingAnimationEntry` does `direction *= stride` there.
* **GBA (ROM instruction check).** +0x40..+0x44: `adds r0, r1, #0; muls r0, r5, r0; strb r0,
  [r4, #0x1a]` (r1 the unmirrored `facing8`, r5 the stride, +0x1A `facing8`); `direction` (r2)
  goes to `DisplayAnimation_SetEntry` unscaled.
* **Reachable.** No. It runs for animation entries of kind 4 (`Actor_PlayAnimationEntry`). Every
  kind-4 entry in `sSceneActorResourceTable` has stride 1, where both forms do nothing, except
  0x97D3 (Otenko, created with a sequence drawable, `Otenko_CreateFromScript`) and 0x2499 (the
  scene character `-k 0x2B`, which `SceneCharacter_PlaceFromScript` also gives a sequence
  drawable); both take the `kind == 1` branch. A keyframe model with stride 0 would have its
  facing zeroed each time.
* **Port and potential.** None in shipped play; a port may write the intended form.

### L35. `TetherActor_UpdateReverseDirectedState` (0804D270): the drag test runs after the copy it tests

* **Code.** `src/objects/coffin/tether_actor.c`, coffin state 17 (Django holds the coffin while it
  tries to walk away after the Pile Driver lets go: `PileDriver_WaitRigIdle` ->
  `TetherActor_BeginDirectedState` -> states 15, 16, and 17 while `tetherMode == 6`). It does
  `actor->position = actor->targetPosition;` and then sets `moving` if `position` and
  `targetPosition` differ by more than 2 in x or z, which they cannot. Its twin for the ordinary
  drag, `TetherActor_UpdateFollowingState` (state 1), runs the same test first and copies x and z
  after it. `targetPosition` is what the player code writes through
  `TetherActor_SetInteractionTarget` (08049B3C) while dragging; otherwise it is the previous
  frame's position (`TetherActor_UpdateWorldPosition`).
* **GBA (ROM instruction check).** +0x1E..+0x2A copy the 8 bytes at +0x3F0 to +0x50; the
  compares at +0x2C..+0x60 reload both and subtract them, so the branch to the `moving = 1` store
  at +0x62 is never taken. `TetherActor_Tick` clears `moving` each frame, so in state 17 it is set
  only by `TetherActor_UpdateReverseDirectedMovement` on the frames the coffin walks by itself
  (`directedTimer <= 29`), and after the kind-5 animation choice, which therefore never sees it.
  `moving` drives `TetherActor_UpdateMovingEffects` (drag sound 0xD2/0xD3 and the dust of
  `TetherActor_EmitDirectionalEffect` every 8 frames).
* **Reachable. Yes (verified).** Replay of `pilot-ancient-tree-pile-driver-escape` (checkpoint
  0025, battery SHA-256 as in the recipe) with probes on 0804D29C (after the copy: r0/r1 the drag
  target), `TetherActor_LimitPlayerDistance` (0804B964, called only on self-walk frames here) and
  `TetherActor_EmitDirectionalEffect` (080489A0): state 17 runs on frames 5620-5810 (191), the
  coffin walks itself on 56 of them, and on 47 of the others the drag moved the target more than
  2 (frames 5756-5770 move it 4-8 units per frame on both axes). The dust ran on frames
  5620-5644 and 5723-5747, all self-walk frames, never on a drag frame. During the state-1
  drags of the same replay (frames 1511-2268) it ran every 8 frames (1513, 1521, 1529, ...).
  Kind 5, the only kind with the walk animation, is never created (both shipped coffins are
  `-k 8` / `-k 9`; D30), so the animation half is latent.
* **Port and potential.** Cosmetic: no drag dust or sound while Django pulls the escaping coffin.
  The port should keep the ROM's order.

### L36. `AreaEffect_AccumulatePlayerResource` (0804E618): the Sol Trance multiplier scales the stored remainder

* **Code.** `src/scene/areas/AreaEffect_AccumulatePlayerResource.c`, called once a frame by the
  area-effect manager's tick (`AreaEffect_ShowEnabledSprites`, `AreaEffect_HideSprites`,
  `AreaEffect_UpdateActionParticles`, `AreaEffect_UpdateResourceFromPlayerFlags`). It adds the
  frame's solar gain to `manager->resourceFraction` (+0x1E: the sun level `gGameState->unk876`
  in sunlight, 8 x level in a lit patch, 40 or 5 in action mode 6), then, if the player's
  `actionMode` (+0x418) is 2 (the Sol Trance; `notes/ledger12_2026-12-09.md`),
  `resourceFraction <<= 2`, and then pays out one energy (`Player_AddEnergy`, +0x428) per whole
  120 and keeps the remainder. The shift applies to the remainder carried from earlier frames as
  well as to this frame's gain, and it runs on frames with no gain at all.
* **GBA (ROM instruction check).** +0xCE..+0xDE: `ldrb` of player +0x418, `cmp r0, #2`, then
  `ldrh r0, [r4, #0x1e]; lsls r0, r0, #2; strh r0, [r4, #0x1e]` (r4 the manager) after the gain
  is stored at +0xCC; the payout loop follows at +0xE0. With no gain the remainder c becomes
  4c mod 120 each frame: it dies only if c is a multiple of 15; otherwise it cycles with period 2
  and pays out energy every other frame (from c = 1: 4, 16, 64, 16, 64, ..., 2 energy per two
  frames).
* **Measured (staged).** Replay of `pilot-ancient-tree-count-rematch` (checkpoint 0026; the
  sensor stays dark): probes on +0xDC (0804E6F4) and the `Player_AddEnergy` call (0804E718).
  Unchanged, the player is in the Sol Trance on frames 9725-13927, the remainder is 0 on all 4,201
  shifted frames and no energy is paid. With `poke 02002402:2 1` (the manager at 020023E4) at poll
  10000 the remainder runs 1, 4, 16, 64, 16, 64, ... from frame 10384 and `Player_AddEnergy(2)`
  runs every second frame until the trance ends (1,770 calls). With the player's energy also
  poked to 100 (of 190) at that poll, it reads 100 at polls 10020-10290 without the remainder and
  118, 148, 178, 190 at polls 10020, 10050, 10080, 10110 with it, in a dark room.
* **Reachable. Yes (verified, bugs8).** Replay of `pilot-sabata-solar-flare` (checkpoint 0033,
  battery SHA-256 as in the recipe; the recipe's own sensor change to 64 lights the arena at sun
  level 10) with probes on +0xDC, +0xE4 and the `Player_AddEnergy` call: before the trance the
  remainder steps by 10 and pays 1 energy every 12 frames; from the trance's first frame (4158)
  the value before the shift runs 80, 90, 10, 50, 90, 10, 50, ... and the payout 2, 3, 0, 1, 3,
  0, 1, ... (4 energy per 3 frames; quadrupling the gain would pay 1 per 3). A second run with
  the sensor darkened (`lux 232`, the recipe's own initial reading) from the trance's first poll
  and, after the recipe, three B taps (the accumulator returns early on frames 4563-4768 until
  they are pressed): the gain falls to 4 and stays there until the trance ends (frame 5403); the
  shift still pays 800 energy over frames 4800-5399 (4/3 a frame; the intended form gives 80).
  The visible effect needs energy below its maximum: in this replay it is full (230 of 230) on
  every payout, so `Player_AddEnergy` clamps and nothing shows. The pure no-light case (gain 0
  with a carried remainder, energy refilled in the dark) was seen only with the staged remainder
  above: the Count rematch trance has no light and remainder 0, and in the Sabata arena the sun
  level stays above 0 for the whole trance.
* **Checked again (bugs9), still unknown.** Three more replays of `pilot-sabata-solar-flare` with
  probes on +0xDC, the payout and `Player_AddEnergy`, and a `watch` on the energy word (0200AE8C).
  (1) With 15 taps each of A, R and B in the trance and 1,100 idle frames after: the trance runs
  frames 4158-5300, mode 1 and gain 10 on every one of its 1,031 probed frames, so no frame has
  gain 0. The energy word is written only by `Player_AddEnergy` in the whole run (155 of 230 when
  the battery loads, full from frame 3159); nothing in the trance spends energy, so every trance
  payout finds 230 of 230 and the overpayment never shows. (2) No input after the recipe: the
  accumulator returns early from frame 4563 to the end of the run (7020), so the idle limit (900
  frames without input) never cuts the gain inside a trance. (3) Keeping the sensor dark until
  frame 3698 (or 4163) so the trance would start below full energy changes the fight: no trance
  happens. A gain of 0 with a carried remainder (sun level 0, shade, or the idle limit in a
  trance) and a visible refill remain unshown in shipped play.
* **Port and potential.** Medium: in a Sol Trance energy refills at about 4/3 a frame at any sun
  level (measured at levels 10 and 4), and in the staged case about one a frame without light.
  The intended form is probably to quadruple the frame's gain; the port keeps the ROM's. The link-play twin,
  `AreaEffect_UpdateLinkPlayerResources` (0804ECD0), has the same gain table and payout loop and
  no Sol Trance factor at all.

### L37. `PileDriverSubject_ApplyContact` (0805CCF0): a hit of equal power makes no progress, a weaker one does

* **Code.** `src/objects/pile_driver/PileDriverSubject_ApplyContact.c`, the contact callback of the
  four Pile Driver generators (`PileDriverSubject_InitCollider`). While the generator is idle
  (state 2) and off cooldown it adds `amount` = the attacker's base power (collider +0x3C) minus
  the generator's own (`-g` second value) to its progress, and starts the generator (state 3) once
  progress reaches the `-g` limit. A negative difference is raised to 1, so a weak hit still counts,
  but a difference of exactly 0 is kept: that hit flashes the generator, plays sound 0x127, starts
  the 12-frame cooldown and adds nothing. Its twin `PileDriverRig_ApplyContact` (08059428) clamps
  its force to 0 with the same `< 0` test, where 0 is the intended floor.
  The `if (x < 0) x = 1;` form recurs in six other places (`Player_ComputeActionScale`,
  `player_cue_dispatch.c`, four in `script_record.c`), so it is a house idiom and each of those
  also lets an exact 0 through; whether 0 matters there was not checked. Here it makes progress
  non-monotonic in the attacker's power (difference -1 gives 1, 0 gives 0).
* **GBA (ROM instruction check).** +0x26..+0x30: `ldrh r1, [r3, #0x3c]; ldrh r0, [r4, #0x3c];
  subs r1, r1, r0; cmp r1, #0; bge +0x32; movs r1, #1`: only a negative result becomes 1.
* **Intent (bugs9, corrected by bugs16).** The engine's damage routines floor their result with
  `<= 0` (`if (dmg <= 0) dmg = 1`): the link-play `Collision_CalculateElementalResponse`, which
  subtracts the defender's power, and the single-player `Collision_CalculateDamageResponse` and
  `PlayerContact_ComputeCost`, which subtract nothing (defense is switched off in this game; see
  former L44 under "Checked, not bugs"). An equal hit there does 1. Here the floor of 1 for a weaker hit shows the generator is meant to
  charge from any hit; only the equal case is left out. The six other `< 0` sites do not decide
  it: four (`script_record.c`) scale or offset a value by a modifier, and the two contact-scale
  sites start at 64 or above and subtract 13 at most once or twice, so their clamp never runs.
* **Reachable. Unknown; staged only.** Shipped scripts create the generators with `-g 1,1`
  (`-m 0`, procedure 6182, the four story Pile Drivers: power 1, one hit) and, in `-m 1`
  (procedure 6183, chosen in procedure 1151), `-g 25,10`, `35,15`, `45,20`, `55,25`, `65,30` for
  difficulty rows 0-4 (default `10,10`): limit, then the generator's collider power. The hits that
  charge them are the player's gun shots (`TimedEffect_SpawnProjectile` sets the shot collider's
  power through `Collider_SetAttackProperties`, watched on 0200BB98), whose power
  `Player_SpawnSelectedAttackProjectile` computes as P + P/10 minus up to P/2 scaled by the life
  missing (P = level + the shot descriptor's power): it takes most integer values between about
  0.6 P and 1.1 P as life changes. Measured: `pilot-pirate-pile-driver-generators` (checkpoint
  0048) hits at power 55 against 1 (difference 54) and `pilot-ancient-tree-pile-driver-volley`
  (0025) at 28 against 1 (difference 27); bugs8 read the generator's power (r0) at +0x2C as the
  difference. A story generator (power 1) would need a shot of power 1; the `-m 1` generators
  (power 10-30) meet a mid-game shot range such as 0025's (about 16-28), but no checkpoint or
  recipe reaches procedure 6183, so an equal shipped hit is unmeasured. Staged: the 0048 replay
  with the four generator colliders' power frozen at 55 (+0x3C of 0200FE7C, 0200F78C, 0200FC2C,
  0200F9DC from poll 1950): the four hits compute 0 and no generator leaves state 2; frozen at 56
  (difference -1, raised to 1) each hit starts its generator (`PileDriverSubject_SetState` 3, then
  4 after 28 frames).
* **Port and potential.** Low: with an attack of exactly the generator's power the generator never
  charges, while a weaker attack charges it 1 per hit. The intended test is probably `<= 0`; the
  port keeps the ROM's.

### L38. `BouncingBomb_TickActive` (08068BE4): bomb speed is the signed sum of its velocity components

* **Code.** `src/objects/bouncing_bombs/BouncingBomb_TickActive.c`, the per-frame tick of the
  bouncing bombs thrown by the mummies and Nidhoggr (`BouncingBomb_Spawn`, callers in
  `mummy_entry.c`, `nidhoggr/duel.c`, `HomingProjectile_UpdateDefaultState`). On landing it damps
  the velocity (x and z by 6/10, y by -4/10) and then stops the bomb when
  `|x + z + y| <= 2` (`SumVelocity`); the whole move step is also skipped when `x + z + y == 0`.
  A speed test wants `|x| + |y| + |z|`: with the signed sum, x and z cancel for a bomb travelling
  along the x = -z diagonal, and a bomb moving (k, 0, -k) counts as at rest. After the damping y
  is normally positive (it was falling, and is negated), so it cancels a negative x or z: the
  stop test depends on the heading, not only on the speed. The twin of this bounce,
  `DebrisMote_Update`'s `Move` (`src/effects/particles/debris_motes.c`, the same 6/10, -4/10 and
  -5/10 factors and the same discarded `Math_Atan2` call), gates its move on
  `x*x + y*y + z*z == 0`, a test with no cancellation.
* **GBA (ROM instruction check).** +0x210..+0x228: `ldrsh` of x, z, y, two `adds`, one
  `rsbs` if negative, `cmp r0, #2; bgt`; +0x1C0..+0x1CE: `adds` of x and z, then `cmn r0, r1` with y.
* **Reachable. Yes (verified).** Replay of `bank0046-nidhoggr-duel` (checkpoint 0046, battery
  SHA-256 as the recipe) with a probe on +0x21C (r0 = x, r1 = z, r2 = y after the damping): the bomb
  at 0200F900 lands with (7, 12, -7), (4, 4, -4) and (2, 1, -2); the last sums to 1, so it is
  stopped with |x| + |y| + |z| = 5. The bomb at 0200FA4C ends at (0, 3, -1): sum 2, stopped with
  4. Of the five stops among the run's 19 landings, these two differ from a magnitude test; the
  other three end at (0, 2, 0), where both agree. Re-measured independently (bugs10, same
  recipe, probes at +0x1CC, +0x21C, +0x22A, +0x232 and +0x1D0): the same 19 landings, 5 stops and
  values. The same run also shows the "still moving" gate: at frames 1919, 1931 and 1936 the bomb
  at 0200F900 is at a bounce's apex with (12, 0, -12), (7, 0, -7) and (4, 0, -4), the sum is 0 and
  the whole move step is skipped, so it hangs in the air for one frame each time. The
  frozen-on-the-ground case (y = 0 at rest on the ground, x = -z) is inferred only.
* **Port and potential.** Low: a bomb thrown or knocked along that diagonal stops sliding a
  bounce or two early, so where it rests (and explodes) depends on its heading. The port keeps
  the ROM's.

### L39. `SceneActorQuery_FindNextInBox` (0806F06C): a skipped actor stalls the scan

* **Code.** `src/scene/room_queries/SceneActorQuery_FindNextInBox.c`, the "next actor inside a
  box" query of the floor switches (`FloorTrap_ApplyContactEffects` loops it with a cursor;
  `FloorTrap_TickIdle` calls it once from cursor 0 to decide whether an actor presses the
  switch). Each pass asks `SceneActorRegistry_FindAvailableAfterId(*cursor)` for the actor after
  the cursor, skips it when its status has bit 0x400, and only then stores its id in `*cursor`.
  A skipped actor therefore leaves the cursor where it was: the next pass returns the same actor,
  and after 20 passes the query returns NULL. Every other rejection in the function (down,
  outside the box) comes after the cursor store, and the sibling
  `SceneActorQuery_FindInRectangle` (0806EFB8, no caller in the ROM) stores the cursor before any test.
* **GBA (ROM instruction check).** +0x1E..+0x2E: `ldr r0, [actor + 0x2D0]`, `ands` with 0x400,
  `bne +0xC0` (the loop counter); the cursor store `str r0, [r8]` is at +0x36, after it.
* **Who has the bit.** The monster initializers that set status bits including 0x400 in the mask: Ghost, Lun
  (0x02100400), Bat, Bee, Crow, Axe (0x02100408), Ivy and Octopus (0x408): monsters that fly or do
  not walk, which a floor switch is meant to ignore.
* **Effect.** When such a monster is the next available actor in the registry list, every actor
  after it is invisible to the switch: a ground monster standing on a floor switch is not caught
  by `FloorTrap_ApplyContactEffects` (which sinks and removes it) and does not press it in
  `FloorTrap_TickIdle`, if a flier precedes it in the list. Django is not affected: the players
  are tested separately (`SceneActorQuery_FindPlayerInBounds`), and only monsters are linked into
  the registry.
* **Callers.** A ROM `bl` scan finds exactly two, at 08107108 (`FloorTrap_ApplyContactEffects`)
  and 08107374 (`FloorTrap_TickIdle`); no word in the ROM holds the address. The sibling
  `SceneActorQuery_FindInRectangle` has no reference at all.
* **Shipped rooms (bugs11).** `FloorTrapPool_Create` (chara C419) appears in four procedures, each
  called once by a room's entry procedure: 3163 (scene 3161), 3612 (scene 3611), 5876 (scene 5875)
  and 5899 (scene 5898). Following every `proc_N` call from those rooms, minus the shared setup
  procedures, the monsters are: scene 3161 none; scene 3611 eight Bats (procedure 3610, eight
  `proc_1537` placements, all `Bat` through 1541/1542); scenes 5875 and 5898 Dogs only (`proc_1521`
  to 1522-1525, all `Dog`). No room has a flier and a walker together, so the hidden-walker case
  cannot arise from shipped data; in scene 3611 the stall happens but the intended scan (skip all
  eight Bats) would also return NULL.
* **Reachable. Yes, the stall; no effect.** Measured (bugs11) in scene 3611 (battery from bank
  0022 with `saves.py set ... story=80 scene=3611 entrance=7`, Continue, 795 frames): both traps
  call `FloorTrap_TickIdle` every frame (1,588 calls, 1,588 queries), and each query called
  `SceneActorRegistry_FindAvailableAfterId` 20 times (31,746), got the same Bat (0x02012574) every
  time, took the bit-0x400 branch at +0x2E every time and returned NULL from the loop end (1,587
  returns, the last cut by the run's end). The other Bats were never examined. The cost is 20
  registry walks per trap per frame while the room is loaded. Earlier probes (bugs10) over the four
  scene 3161 coffin-trap recipes found no actor in any scan, as expected for a room without
  monsters.
* **Port and potential.** None in shipped data; a cost of 40 list walks a frame in scene 3611. A
  room with a flier ahead of a walker on a trap would show it. The port keeps the ROM's.

### L40. `SceneActorMovement_UpdateAnimationAndTerrain` (08074EB0) and `SceneActorMotion_Update` (0807A8CC): the two "has it moved" tests disagree

* **Code.** `src/scene/actor/placement/SceneActorMovement_UpdateAnimationAndTerrain.c`, the
  per-frame update of every registry monster (`SceneActor_UpdateActiveCallbacks`). It sets the
  "moving" bit 0x2000 in `reactionFlags` when `body.motion.x || body.motion.z`; otherwise it
  compares the position with last frame's and sets the bit only if `previousX != x` **and then**
  `previousZ != z`. The bit gates the terrain reactions: on a frame where the terrain cell changed,
  a pit cell (flag 0x40, at or below ground) sinks and removes the monster, and a hazard cell
  (0x80, with world flag 0x10) damages it. The motion test uses `||`; the position test, which
  stands in for it when something else moved the body, needs both axes, so a move along one axis
  is treated as standing still.
* **GBA (ROM instruction check).** +0x228..+0x244: `ldrsh` of previous x (+0x2FC) and x (+0x5C),
  `cmp`, `beq +0x266` (skip); +0x246..+0x25A: previous z (+0x300) and z (+0x60), `cmp`, `beq +0x266`;
  the `orrs` of 0x2000 at +0x25C runs only when both differ.
* **Effect (inferred).** The terrain cell is recomputed every frame regardless, so the cell change
  is consumed on the frame the bit is missing: a monster moved along one axis into a pit or
  hazard cell is not caught there, and later checks fire only on the next cell change.
* **Who moves a monster without `body.motion`.** Most direct position writes in `src/monsters/`
  and `src/scene/` set both axes (spawn and route teleports, `+= 0x20` on both). The one-axis
  case found is `Slime_ResolveBodyContact` (0808E2CC): a contact whose collider has flag 0x800
  (the puzzle block's step collider, `Collider_Init(..., 0x2801, ...)` in `puzzle_blocks.c`)
  shifts the Slime by one axis (the other component is set to 0) and zeroes its motion.
  Procedures that reach both a Slime spawn (`command C3BC`) and a puzzle block spawn, shared setup
  excluded: 3665, 3905, 4737, 5894.
* **The second copy is inverted.** `SceneActorMotion_Update` (`src/scene/actor/behavior/`), the
  same update for the monsters that go through `SceneActor_UpdateBehaviorCallbacks` (Ghoul,
  Spider, Vorn, Golem, Mummy, Dog, Mimic, Axe) and `Skeleton_UpdateBehaviorCallbacks`, has the
  identical block with `previousX == x` and then `previousZ == z`: ROM +0x24E `cmp; bne +0x272`,
  +0x264 `cmp; bne +0x272`, `orrs` 0x2000 at +0x268. So with no motion it sets the bit when the
  monster has **not** moved, and never when it was displaced. The `SceneActor_UpdateActiveCallbacks`
  monsters (Slime, Bee, Ghost, Lun, Crow, Centipede, Octopus, Ivy) get the `!=`/`!=` copy. Neither
  is `previousX != x || previousZ != z`, the test the `||` motion branch implies; the two copies
  cannot both be what was meant.
* **Effect of the inverted copy (inferred).** A standing monster gets the bit every frame:
  `Obj_StepPosition` with zero motion, the terrain block with an unchanged cell (no pit or hazard
  can fire), and the `RepeatedEffect_RequestNearby` path (status bit 0x10000, set by category 3 or
  by the monster's own animation keyframes). A monster moved without motion (any
  teleport or push) skips the pit and hazard checks for that cell change.
* **Not a misnamed "blocked" test.** The same bit is set unconditionally by the motion branch just
  above and is the only gate for `Obj_StepPosition` and the terrain block in both copies, which are
  otherwise instruction for instruction the same; it cannot mean "moving" on one branch and
  "standing" on the other.
* **Measured (bugs13).** Replay of `pilot-white-forest-ghoul` (checkpoint 0029, 5,817 polls) with
  harness probes at the tests of both copies. Inverted copy (three monsters on that path): 1,316
  frames took the no-motion branch; on all 1,313 where the position was unchanged the bit was set
  and `Obj_StepPosition` ran; the 3 where it had changed were each monster's first update (previous
  position still 0,0) and got neither the step nor the terrain checks. 93 calls of
  `RepeatedEffect_RequestNearby` came from that copy, all on standing frames: the Ghoul's animation
  keyframes set status bit 0x10000 (`Bat_LookupAnimationEntry`), and the standing bit lets the
  footstep request through, which the other copy only does for a moving monster. That room has no
  repeated-effect manager (all 155 requests in the run, the player's included, returned at the NULL
  check), so nothing visible followed; the four rooms that create repeated effects (procedures 3274,
  4063, 4097, 4128 via 1167) were not checked for these monsters. `!=`/`!=` copy: 959 no-motion
  frames, 5 displacements, all on both axes (four first updates and one knockback at frame 5593),
  so the one-axis case was not exercised.
* **Reachable.** Inverted copy: *yes* for the bit (every standing frame, every spawn frame of the
  Ghoul-path monsters, measured above); a visible effect is unknown. One-axis case: unknown; it needs
  a block pushed into a Slime that is not walking that frame, next to a pit or hazard cell at the
  same ground height (the push is refused when the target cell's height differs).
* **Port and potential.** None known. The port keeps the ROM's tests.

### L41. `Collision_CalculateDamageResponse` (0821FF8C), `Collision_CalculateElementalResponse` (08220204) and `SceneActorReaction_HandleColliderContact` (0807E9D0): the "same facing" test ignores the wrap at angle 0

* **Code.** Both compare an attacker's and a defender's collider `direction` (a byte, 256 per turn)
  with `abs(a - b) <= 32` when both colliders carry flag 0x100. In `src/scene/collision/collider.c`
  (`Collision_CalculateElementalResponse`, the damage formula used when `gEngineFlags & 0x4800`, link
  mode) a pass multiplies the cost by 1.5 and sets cost flag 8: a hit on a defender facing the same
  way as the attacker, from behind. In `SceneActorReaction_HandleColliderContact` (the Ghoul, Vorn
  and Mummy path with status bit 0x8000000, a contact without collider flag 1) a pass sets the hit
  lock timer and returns early.
* **GBA (ROM instruction check).** Elemental +0xEE..+0xFE: two `ldrb` of +0x42, `subs`, `bge`/`rsbs`,
  `cmp r0, #0x20`. HandleColliderContact +0xF8..+0x10A: the same. No sign-extension of the difference,
  so 0xF0 against 0x10 (32 apart) gives 224 and fails, while 0x10 against 0x30 passes. With
  eight-way facings the pair 0x00/0xE0 is the only neighbor pair refused. Elsewhere the authors wrap
  such differences with `(s8)(a - b)` (`SabataMove_Turn`,
  `Ratatosk_UpdateTurnToSavedAngle`).
* **Third copy (bugs14).** `Collision_CalculateDamageResponse` (0821FF8C, same file, 41 call sites:
  the ordinary damage formula) has the same test in a helper inlined three times (+0x84..+0x8C,
  +0x11E..+0x126, +0x1D6..+0x1DE, each `subs`, `bge`/`rsbs`, `cmp #0x20`): with flag 0x100 on both
  colliders a pass adds a quarter of the damage and sets cost flag 8. The link copy's flag matters
  as well: `Player_ApplyContactCosts` (the link attack collider's callback, which calls
  `Collision_CalculateElementalResponse`) quarters a hit that lacks flag 8 in one action mode.
* **Measured.** Probes on the three compares: `pilot-axe-3998-fight` (0029) reaches the third one
  42 times in 203 calls; the byte pairs are 32/64 (18, bonus), 192/194 (3) and 192/224 (2, bonus),
  the rest 64 or more apart. `pilot-white-forest-ghoul`: 9 compares, 0xC0 against 0x40/0x44 (no
  bonus). No pair straddling 0 occurred, so the loss is shown by the arithmetic only (0xE0 against
  0x00 is 32 apart and refused; 0xC0 against 0xE0 passes).
* **Sibling.** `Centipede_ResolveBlockedMovement` wraps its turn difference into -128..128 before
  `abs`, the form these tests lack.
* **Reachable.** Ordinary damage copy: the test runs in ordinary play (above); a hit across angle 0
  needs the attacker and defender on opposite sides of heading 0, not observed. Link copy: only in
  link battles (not replayed). Monster copy: unknown; the `pilot-axe-3998-fight` replay calls
  `SceneActorReaction_HandleColliderContact` 46 times, none on this path, and which attack colliders
  carry flag 0x100 without flag 1 was not established.
* **Port and potential.** The back-hit bonus and the monster stun are not granted across angle 0.
  The port keeps the ROM's test.

### L42. GCL proc 1074 (08DE14F4): the sun bridge trigger assigns instead of testing

* **Code.** Stage 100 (scene 3510, setup 3512) calls 1074 to build a one-tile sun bridge: a display
  track, a terrain modifier and a contact trigger, watched over sunlight levels 1 to 8. The trigger
  reads `if ($sun_bridge_active = 1) {`: operator byte B6 (assignment) at 08DE14F4 where AB
  (equality) was meant. Contact therefore sets the flag even when the tile is absent; the
  in-range callback 1075 sees the flag and skips showing the track and enabling the terrain.
* **GBA.** Byte checked in review: `B6` at 08DE14F4. The fall was reported by the Codex batch of
  2026-12-12 (`notes/sun_bridge_2026-12-12.md`): stepping onto the tile on the frame the light
  reaches it keeps the tile hidden and Django falls; the same battery and inputs with the one byte
  changed to AB keep him on the bridge.
* **Reachable.** Yes, with timing (a staged room entry on a retail image; not rerun in review).
* **Fix.** `tools.gclsubset.sunbridge` builds the optional one-byte patch; the normal build keeps B6.

### L43. GCL proc 2019 (08DF8665): Kid counts every photo when you have one

* **Code.** 2019 counts the photos in the GameState word at +0x728 by looping 27 times over
  `mask && (1 << i)`: operator byte B5 (logical AND, VM operator 21) at 08DF8665 where B2
  (bitwise AND, 18) was meant. With one photo present both operands are nonzero on every pass, so
  the count is 27. `Collection_CountUnlockedEntries` (the album's own count) tests each bit
  correctly.
* **GBA.** Byte checked in review: `B5` at 08DF8665. Reported by the Codex batch
  (`notes/photos_2026-12-12.md`, 8 mGBA runs): masks 1 and 3 count 27 and select text 3175 (the
  full-collection story) instead of 3163 / 3170.
* **Reachable.** Yes, in chapter six through 2004 and 2017 (reported; not rerun in review).
* **Fix.** `tools.gclsubset.photos` builds the optional one-byte patch.

### L45. `Terrain_StepTowardCellBoundary` (0821D178): a straight step toward -x or -z never leaves the cell

* **Code.** The function moves a probe point from `from` to the next cell edge toward `to`. The
  diagonal cases put a step toward -z at `z0 - 1` and toward -x at `x0 - 1` (inside the next
  cell); the two axis cases (dx == 0 or dz == 0) put it at `z0` / `x0`, the current cell's own
  low edge. From there the next call computes the same `z0` and returns the same point, so
  `Terrain_IsSegmentBelowHeightLimit` (0821D4F0) spends all its steps in one cell and returns 0
  ("blocked"). Steps toward +x and +z use `x1` / `z1` and advance.
* **GBA (measured by bugs15, repeated by bugs16).** `pilot-sabata-defeat` (battery from bank 0033,
  SHA-256 matches the recipe), probes on the walk entry 0821D4F0 and the step entry 0821D178 with
  the points read from memory: 2014 walks, 161 straight -z walks, 158 of them stuck (the other 3
  ended inside the starting cell), no straight -x, +x walks; all 158 from
  `Sabata_CanSeePlayer` (return address 0817A30D). Example, frame 3133: from (2440, 2136)
  to (2440, 2036), 100 units straight ahead; step 1 reaches z 2048, steps 2-10 repeat
  (2440, 2048), result 0. Whether the true line was open was not checked walk by walk; the
  answer is 0 whatever the terrain, since the loop never looks at the next cell.
* **Reachable.** Yes (measured). Other callers (`Sabata_FindClearPointAround` at the cardinal
  angles 128 and 192, the Spider, the Golem, `SceneActorContacts_EvaluateCandidate`) need an
  exactly shared x or z coordinate.
* **Potential.** Low: Sabata and the others treat a straight line due -x or -z as blocked.
  `#ifdef UBFIX` fix: `p.z = z0 - 1` and `p.x = x0 - 1` in the axis branches.

### L46. `Player_ModifyValueByMissingLife` (0813E1D8) and `Player_ModifyValueByRemainingLife` (0813E208): the life ratio is 0

* **Code.** `b = Div(lifeMax - life, lifeMax); return n / 4 + n * b;` (modifier 2) and
  `n + n / 10 - (n / 2) * Div(lifeMax - life, lifeMax)` (modifier 3). The integer division
  comes before the multiply (ROM: `bl Div` then `muls`), so the ratio is 0 for any life above 0:
  modifier 2 is a flat +25%, modifier 3 a flat +110% (it returns the whole value, which the
  caller adds again). The same file's `Player_GetLifeRatioModifier`,
  `Player_CalculateTotalAttackPower` and the shot power in `Player_SpawnSelectedAttackProjectile`
  (L37) multiply first.
* **Data (bugs15, corrected by bugs16).** The equipment table `gEquipmentDefinitions` at 08E6092C lists modifier 2 as
  the default of kind 28 and modifier 17 for kind 26; no row has 3. For swords those defaults do
  not reach the player: `ActionRecord_CopyFromEntry` overwrites the descriptor's modifier words
  with the inventory record's own, and no sword record in the 83 bank saves carries a modifier.
* **GBA (measured, bugs16).** `b40-frost-axe-outcome` (bank 0029 with the recipe's solar baseline,
  SHA-256 matches): at frame 67563 the status display computes the attack figure with a frame
  selected (item slot 8, action mode 4) and modifier 2 installed in two slots; life is 65 of 220
  and the two calls return 7 for 29 and 9 for 36, exactly n / 4. With the multiply first they
  would return 27 and 34. `lifeless-town-after-armor-outcome` (bank 0011) runs modifier 2 four
  times in the equipment preview at full life. Where the run's modifier 2 comes from was not
  traced.
* **Reachable.** Modifier 2: yes (measured). Modifier 3: no descriptor carries it. The intent (a
  bonus that grows as life drops) is read from the name and the dead ratio.
* **Fix.** `#ifdef UBFIX`: `Div(n * (lifeMax - life), lifeMax)`.

### L47. `Player_CalculateTotalAttackPower` (0814A7D8): the weapon modifiers are applied twice

* **Code.** It calls `Player_CalculateBaseAttackPower`, which for action modes 0-2 returns
  `Player_CalculateActionStat` (0814A530), which already adds each `statModifierCallbacks[i]`
  result; it then runs the same loop again (ROM: the second loop at +0xC..+0x2A over +0xC78).
  For mode 4 (a frame selected) the base is `Player_GetSpecialAttackPower`, which applies none,
  so there the second loop is the only one and is needed. The normal swing
  (`Player_UpdateAttackColliderMotion`) calls `Player_CalculateActionStat` directly (once); the
  status display (`Hud_DrawActiveStatValue`) and `Player_GetAttackPower` (the weapon-cue combo
  through `Player_InitializeActionContact`, and `Player_UpdateSelectedSpinAttack`) get it twice
  for a sword.
* **GBA (measured, bugs16).** `b40-frost-axe-outcome`: 35 calls, 32 from
  `Player_InitializeActionContact` and 3 from the status display. 34 are in modes 0-2 and go
  through `Player_CalculateActionStat` (base 55) with no modifier installed, so the doubling
  changes nothing there. The one call with modifiers installed (frame 67563, status display) is
  mode 4, where the single application is right (29 -> 36 -> 45, L46).
* **Reachable.** Unknown, from the code only: it needs a sword carrying modifier 2 or 17 while in
  modes 0-2. No sword record in the 83 bank saves carries a modifier (L46), so no replay shows it.
* **Fix.** `#ifdef UBFIX`: skip the loop when `statBOverrideEnabled <= 2`.

### L48. `Player_UpdateGrabMotion` (0814C3A4): a drain that tops up life shows no number

* **Code.** `life += damage; if (life >= maxLife) { damage = maxLife - life; life = maxLife; }
  if (damage > 0) DamageNumberDisplay_Show(...)`: the difference is taken after the add, so it
  is 0 or negative (ROM +0x66A..+0x686: `adds`, `strh`, then `subs r2, maxLife, life` and
  `ble`). `Player_UpdateStatARestoreAction` and `Player_RestoreHealthFromContact` compute the same
  cap from the old life and do show the partial heal, so "no number when you reach the top" is
  not the house rule; this is the same cap written in the wrong order.
* **GBA (measured by bugs15, repeated by bugs16).** `pilot-hresvelgr-dark-fang` (bank 0023,
  SHA-256 matches), probes at 0814CA0E/0814CA28/0814CA42: the first bite at life 145/220 drains
  120, life becomes 265, clamps to 220, damage = -45: life rose by 75 and no number appeared (no
  call). Nine later bites at full life give -120 and also show nothing, correctly.
* **Reachable.** Yes (measured). Cosmetic. `#ifdef UBFIX`: `damage = maxLife - (life - damage)`.

### L49. `Player_UpdateSustainedSpinAttack` (0814EEE0): no-energy sound stopped instead of played

* **Code.** When `energy < cost` (or the override mode is 6) it sets phase 5 and calls
  `Sound_StopSong(0xD5)` (ROM +0xDE). 0xD5 (named SOUND_PLAYER_CHARGE_NO_ENERGY in `player.h`) is the no-energy
  buzzer that `Player_UpdateAttachedChargeTiers`, `Player_UpdateSelectedAttackCharge`,
  `Player_UpdateAttachedAttackCharge` and `Player_SpawnSelectedAttackProjectile` play in the same
  spot; nothing starts it before, so the stop does nothing.
* **Reachable.** Unknown, from the code only: special attack 11 selected with too little energy
  (it is installed for kind 11 in `player_visuals.c`); no ledger recipe runs the function, and
  whether a shipped save owns special attack 11 was not checked.
* **Fix.** `#ifdef UBFIX`: `Sound_PlaySong(0xD5)`.

### L50. `Player_UpdateAttachedAttackCharge` (0814F328): the second charge tier repeats the first

* **Code.** Phase 2 (charge value above 1) sets `chargeTier = 1`, `contactMagnitude = 30`; phase 3
  (above 2) sets the same `1` and `30` (ROM: `movs r0, #0x1e` at +0x1E4 and +0x248). Its siblings
  set 2 / 60 at the second tier (`Player_UpdateSelectedAttackCharge`;
  `Player_UpdateAttachedChargeTiers` sets 60). The magnitude is the recoil speed; the tier is read
  by the spin attacks.
* **Reachable.** Unknown, from the code only: the function handles weapon kind 0x30; no ledger
  recipe runs it.
* **Fix.** `#ifdef UBFIX`: `chargeTier = 2; contactMagnitude = 60` in phase 3.

### L51. `ScenePool_ApplyMotionInput` (0811CD70): braking copies the lateral speed into the forward speed

* **Code.** Under bounds flag 0x400: `forwardSpeed = (lateralSpeed << 3) >> 4;
  lateralSpeed = (lateralSpeed << 3) >> 4;` (ROM +0xB8..+0xCE: both read +0x5B4, the first stores
  to +0x5AC). The second line halves its own field; the first takes the other field. The two are
  separate s32 speeds (`scene_pool.h`), fed by acceleration and by steering; the decay code
  elsewhere handles each separately.
* **GBA (measured, bugs16).** `pilot-vanargand-head-chase` (bank 0071, SHA-256 matches): the
  braking branch (0811CE26) runs 355 times between frames 7462 and 10771; forward speed is 12288
  at every entry and lateral speed 0..2322, so the store sets forward to 0..1161. Something
  restores 12288 before the next call; what the one-frame value does on screen was not measured.
* **Reachable.** Yes (measured).
* **Fix.** `#ifdef UBFIX`: `forwardSpeed = (forwardSpeed << 3) >> 4`.

### L52. `SceneryMotion_SteerXZ` (081B89C0) and `SceneryMotion_SteerXY` (081B8B38): the arrival step overshoots

* **Code.** Within one step of the target they compute the exact remaining offset
  (`polar(offset, angle, sqrt(d²))`), set state 2 and result 1, then fall through to the steering
  code, which overwrites the offset with a full `radius` step and adds it. The mover stops (state
  2 ends `MotionTrack_Update`) up to `radius` past or beside the target.
* **GBA (measured, bugs16, XZ only).** `bank0070-vanargand-drain` (bank 0070, SHA-256 matches):
  81 calls, two arrivals, step radius 12: one stops at (1167, -212) for target (1161, -209),
  7 units off; the other lands exactly (the full step happened to match). `SceneryMotion_SteerXY`
  has no recipe.
* **Reachable.** XZ: yes (measured). XY: unknown. Cosmetic.
* **Fix.** `#ifdef UBFIX`: add the landing offset and return right after setting state 2.

### L53. `LootDepositCallbackPool_RefreshHealthDisplay` (081056A0): early hits release the burst again and again

* **Code.** Status flag 1 marks "first-sight burst released"; `LootDepositFeedback_CheckPlayerRange`
  releases it (`LootDepositFeedback_SetState(entry, 2)`, two spawns) and sets the flag when the
  player comes within range. This hit handler releases the same burst when the flag is clear but
  never sets it, so each hit before the player is in range spawns two more (while
  `spawnTarget > spawnIndex`), and the range check later spawns two again with no target check.
* **Reachable.** Unknown, from the code only: it needs a hit from outside the trigger range (378
  units in the shipped procedures 10799-10801; melee reach is inside it). Not replayed.
* **Fix.** `#ifdef UBFIX`: `LootDepositPool_AddStatusFlags(entry, 1)` after the burst.

### L54. `Player_UpdateTargetMotion` (0814B1F8) and two cues: a phase counter advanced twice per frame

* **Code.** In the return-flight phases (4 and 6) of `Player_UpdateTargetMotion` and phase 3 of
  `PlayerCue_UpdateTargetDash` (081561EC), the not-yet-arrived arm does `tetherFrame++` and the
  phase end does it again. The 0x59-frame timeout fires after about 45 frames, and the
  `if (tetherFrame == 0)` start of the return animation (0x1A4/0x1A9) can only run on the arrival
  frame. `PlayerCue_UpdateAlternateFormChange` (08152C3C) phase 4 increments at the top and in
  the `> 29` test (about 15 frames for 30) and restarts keyframes 0x1AB every frame in action
  mode 2; its sibling `PlayerCue_UpdateFormChange` increments once and guards the restart.
* **Reachable.** `Player_UpdateTargetMotion`: yes (sequence 38 in action mode 2; the ledger lists
  b29, b37, b40 and others). The dash cue: `pilot-ratatosk-trinity-cutscene`. The form change cue:
  unknown. The doubled count is from the code only (the source matches the ROM byte for byte);
  the on-screen effect was not checked.
* **Fix.** `#ifdef UBFIX`: drop the increment in the travel arm (and the first one in the cue).

### L55. `PlayerCue_Motion7Variant7` (0815B968): the action-mode 3-5 path falls through

* **Code.** `if ((u8)(actionMode - 3) <= 2) PlayerCue_Motion7Turn(...);` and then, with no `else`
  or `return`, the generic path: facing, `ActorSequence_Begin(player, 7, 7)` and
  `PlayerCue_UpdateScaleTransition`, which replace the mode-specific sequence 7/0, facing and fade
  callback `PlayerCue_Motion7Turn` just installed. `PlayerCue_Motion7Variant3` branches per mode.
* **Reachable.** Unknown, from the code only: only `PlayerCue_Dispatch` case 21 calls it; no
  ledger coverage.
* **Fix.** `#ifdef UBFIX`: `return` after the `PlayerCue_Motion7Turn` call.

### L56. `ActorMotion_SetKnockback` (0811FCB4): x difference in all three components

* **Code.** `delta.x = self.x - them.x; delta.y = self.x - them.x; delta.z = self.x - them.x;`
  then `Math_Atan2(delta.x, delta.z)`: always one of two diagonals. `Actor_ApplyKnockback` in the
  same file uses the z difference.
* **Reachable.** No: it is the callback of the Sabata rider's `collisionBody`, which
  `ActorCollision_InitBounds` initializes but never inserts into the spatial index (only
  `contactHeader` is). From the code only.
* **Fix.** `#ifdef UBFIX`: `self.y - them.y`, `self.z - them.z`.

### L57. `Player_BeginInterpolatedMovement` (08159C0C): tests sequence 0x18 for a 0x19 state

* **Code.** `if (tetherMode != 0x18) Player_InitState25(p);` but `Player_InitState25` begins
  sequence 0x19, and `Player_ApplyInterpolatedMovement` and `Player_EndState25` return -1 unless
  the mode is 0x19. The 0x18 test matches `Player_BeginPositionRequest`, which it resembles. A
  player already in sequence 0x18 is not moved to 0x19, and the follow-up calls fail; one already
  in 0x19 is restarted.
* **GBA (measured, bugs16).** The ROM compares +0x457 with 0x18 (+0x2E). The only caller is
  `Ratatosk_UpdatePuppeteer`; in `pilot-ratatosk-orbit-struggle`,
  `bank0064-ratatosk-live` and `ratatosk-defeat` it runs once each with the player in sequence
  0x1D, so `Player_InitState25` runs, and the follow-ups (`Player_ApplyInterpolatedMovement`,
  `Player_EndState25`) find 0x19 as they need. A player already in 0x18 at that moment was not
  seen.
* **Reachable.** The function yes; the faulty case unknown (measured as above).
* **Fix.** `#ifdef UBFIX`: `!= 0x19`.

### L58. `Count_StepPattern` (08022D24): only the first row of each attack pattern runs

* **Code.** `Count_StepPattern` reads `table[patternRow * 8 + patternColumn]` and advances only
  the column, wrapping it at 8. The four tables `Count_StepPatternForFight` chooses from (one per
  fight kind, script `B`) each hold 32 entries, four rows of eight. Nothing writes `patternRow`
  (Count +0x3B0): no Count unit stores it, and `Task_Create`'s clear leaves it 0. So the Count
  repeats the first eight steps of his table for the whole fight; for fight kind 0 that is bat
  shot, bat shot, draw back and dash, draw back and dash, impact hazard, bat shot, impact hazard,
  then the swarm or the flash. Rows 1 to 3 (with, for kind 0, other orders of the same attacks)
  never play.
* **GBA (measured).** Bank 0013, the movie of `pilot-lifeless-town-count` up to the arena, then the
  player idle with life frozen: a probe on `Count_StepPattern` saw 48 steps over 15,000 frames,
  row 0 every time, the column cycling 0 to 7, the steps 0, 0, 2, 2, 1, 0, 1, 4. A `watch` on
  +0x3B0 saw only the BIOS clears when the task block was allocated. Fight kinds 1 to 3 (other
  Count fights) were not run; the code is the same for them.
* **Reachable.** Yes, every Count fight.
* **Fix.** Unknown: the code does not say how the row was meant to be chosen (health, a timer or
  at random). The tables' later rows are the evidence that one was.

## Checked, not bugs

* Former L44, `Collision_CalculateDamageResponse` (0821FF8C): the ordinary hit formula never
  subtracts the defender's collider power, and its "ignore defense" test (reaction flag 0x1000)
  has two identical arms (ROM 0821FFA8 / 0821FFAE both load the attacker's +0x3C). bugs16 found
  this to be the game's design, not a slip: defense is switched off in single play. The player's
  version `PlayerContact_ComputeCost` (0815E034) has the same shape (the 0x1000 test is computed
  and discarded), the player's body collider is given power 0 in every form, with a leftover
  level-and-cap computation from Boktai 2's defense routine (`player_core.c`), and the twin that
  does subtract, `Collision_CalculateElementalResponse` (08220204), is chosen by
  `SceneActorReaction_HandleColliderContact` only in link play (`gEngineFlags & 0x4800`) and by
  the link player's contact callbacks (`Player_ApplyContact`); the coverage ledger has no recipe
  that runs it. A monster's own collider power is its body's contact
  attack (Ratatosk's body: 40), not a defense. Measured with `probemem` on 0821FF8C/082201FE in
  four fights: `pilot-axe-3998-fight` 177 computed hits, `pilot-sabata-defeat` 14,
  `pilot-skeleton-3232-fight` 55 (defender power 0 in all), `pilot-ratatosk-full-battle` 32
  (defender power 40, damage 119/124/129 = the attacker's power, unchanged). The subtracting twin
  never ran in the Axe fight. The 0x1000 flag is a no-op in single play.

* `Time_CalculateModifiedJulianDate` (08229468) and the wireless trade menu
  (`WirelessGameMenu_UpdateActiveRound`, `WirelessGameMenu_UpdateSelectionExchange`): the only
  `(unsigned)` conversions of a floating value. agbcc calls `Libgcc_ConvertDoubleToUint32`
  (0824930C), where a negative value wraps (-1.5 gives FFFFFFFF; a host's conversion gives 0),
  but the operands are unsigned (the date) or the constant 0 (the trade menu), so no negative
  value reaches them. The port follows the ROM routine anyway (port/core/armops.py `arm_float`,
  measured by the mGBA oracle).

* `ply_xwave` (m4a): `wav` is uninitialized in C, but all four bytes are overwritten before use.
* `rfu_STC_setSendData_org` (librfu): `llFrameSize_p` is set on every path the mode checks allow.
* `WarpCircle_IsTetherNearby`: its box test does not take absolute values, but the circle test
  that follows covers both sides; `FloorTrap_IsTetherNearby` is a square by design.
* Bank saves 0041, 0053, 0057 and 0068 that stay black after Continue: the ROM does the same with
  those batteries; a property of the savestate bank, not of the game (pilot note, branch
  `claude/wk-pilot-d`).
* Vanargand head motion modes (`VanargandHead_SetMotionMode`, table `gVanargandHeadMotionHandlers`): no shipped
  GCL issues script command 0xD826 (the head is always created with `-i 1`; scripts send it
  commands 58, 61, 62 and 63), but `CoffinBike_StopWithMessage` (08119F9C) sends command 65 to
  receiver 0x7c56, and `VanargandHead_DispatchPendingCommands` case 65 calls
  `VanargandHead_SetMotionMode(actor, 0)`. The mode table is reached in shipped play, so its
  unentered phases are not dead code; they need longer play (note `staged-frontier-7`).
