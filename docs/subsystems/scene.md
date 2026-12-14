# The scene: room actors, collision, terrain and the managers every room runs

Tags: #scene #scene-actors #collision #terrain #subsystems

Code: `src/scene/` (975 functions). Read from the matched C on 2026-12-13; nothing here was
measured in the emulator unless it says so. Names marked (low) are readings from the code,
not checked in play. The base object every enemy is built on, `struct RoomActor`, is
described member by member in [OBJECT_MODEL.md](../OBJECT_MODEL.md) ("Family 2: registry
actors"); this document is the map around it.

## What lives where

| Directory | What it is | Entry points |
|---|---|---|
| `scene/actor/registry/` | the registry manager: a task that owns the linked list of room actors and calls them every frame | `SceneActorRegistry_CreateManager`, `_LinkActor`, `_UpdateActors`, `_UnlinkActor`, `_DestroyActors` |
| `scene/actor/behavior/` | the default three-level state machine and its dispatchers | `SceneActorBehavior_InstallCallbackTables`, `SceneActorState_Dispatch*`, `SceneActor_UpdateBehaviorCallbacks` |
| `scene/actor/reaction/` | being hit: damage, stagger, defeat, contact routes; choosing a contact target | `SceneActorReaction_HandleColliderContact`, `_ResolveDamage`, `_BeginDefeatBurst`, `SceneActorContacts_*`, `SceneActorControl_DispatchControl` |
| `scene/actor/placement/` | placement and movement helpers shared by every class (height, terrain, hiding and showing) | `SceneActorPlacement_*`, `SceneActorMovement_*`, `SceneActorTerrain_*`, `SceneActorCollision_Init*` |
| `scene/actor/control/` | two unrelated things: the **Bat's** flight code (`Bat_*.c`, `bat_flight.c`), and a small pool of script-placed markers (`SceneActorControl_CreateFromScript` ... `_ReturnImmediately`, 0x08066F90..0x08067C0C) | see "The Bat" below |
| `scene/actor/attachment/` | parts that hang off an actor: sprites, meters, value digits, detached pieces | `ActorAttachment_*`, `SceneActorAttachment_*` |
| `scene/actor/animation/` | palette transitions and animation selection by direction | `SceneActorAnimation_Select*`, `SceneActorPalette_*` |
| `scene/actor/actor_pool/`, `steering_actor/`, `route_sprite_actor/` | pool-slot actors (Family 3 in OBJECT_MODEL): lighter objects owned by a manager task | `ActorPool_*`, `SceneSteeringActor_*`, `RouteSpriteActor_*` |
| `scene/actor/` (top) | the boss-slot table and per-actor effects | `SceneActors_Register`, `SceneActors_GetBySlot`, `ActorParticles_*` |
| `scene/collision/` | the collider manager, the damage formula, segment and box tests | `Collider_*`, `Collision_CalculateDamageResponse`, `Collision_ProcessPairs` |
| `scene/collision/body/` | scene bodies: the id, position and motion every actor and object registers | `SceneBody_*` |
| `scene/collision/stimulus/` | short-lived points of interest (eight slots) that enemies can notice | `SceneStimulus_Post`, `_AddTagged`, `_FindOverlap` |
| `scene/terrain/` | the cell grid (heights, flags), movement against it, the navigation mesh, overlays and modifiers | `Terrain_*`, `NavMesh_*`, `TerrainOverlay_*`, `TerrainModifiers_*` |
| `scene/terrain/path/` | scripted paths (point lists) and route cursors | `Path_*`, `Route_*` |
| `scene/areas/` | scripted sunlit rectangles that scale the player's solar gain | `AreaEffect_*` |
| `scene/camera/` | the camera and what it follows | `Camera_Update`, `CameraTracking_*` |
| `scene/lifecycle/` | starting, restarting and tearing down a scene | `SceneLifecycle_*` |

## The room actors

### Creation

A room script places an enemy with a creator such as `Bat_Create` or `Skeleton_Create`
(`src/monsters/`). The creator allocates the class (`Heap_Alloc(sizeof(struct Bat))`, 0x43C
bytes), clears it and calls the class's `X_Init`, which:

1. calls `SceneActorRegistry_SetObjectContext(actor, actor, kind, object)`: `RoomActor.context`
   becomes the actor itself (every class does this; the registry passes `context` to every
   method and frees it on removal);
2. reads the placement keywords from the script (`Script_SeekToKeyword`, `MonsterInit_Read*`),
   sets the category (`MonsterInit_SetCategory`, `enum MonsterCategory` in
   `include/link/session/room_actor.h`), the drawable, colliders and shadow;
3. installs its methods and tables (OBJECT_MODEL "The methods"), then the default state-machine
   tables (`SceneActorBehavior_InstallCallbackTables`) and its own replacements;
4. links itself with `SceneActorRegistry_LinkActor`.

`SceneActorRegistry_LinkActor` refuses the actor when twenty are already linked
(`manager->linkedCount > 19`), when an actor with the same body id is linked, or, when game
state flag `flags868` bit 2 is set, when `SceneActorRecord_CanRecordPair` says this
(script procedure, body id) pair was already recorded (low: read as "a defeated placement
does not come back"). On success it pushes a node on `gSceneActorRegistryNode`, adds the
body to the terrain overlay unless status bit 0x2000000 is set, and makes sure the shared
subsystems exist (`SceneActorRegistry_EnsureActorSubsystems`).

### Every frame

The manager task (`SceneActorRegistry_CreateManager`: task list 8) walks the list in
`SceneActorRegistry_UpdateActors`:

* an actor with reaction flag 0x1000 is removed: its `destroy` method runs, then the block is
  freed;
* otherwise its `update` method runs with `context`;
* then, if `gGameState->flags868` bit 1 is set, the sun level is above 0, the actor is in the
  player's region, enabled, not already down and not exempt (status bit 8, behavior bit 2,
  motion bit 0x4000), its health is set to 0 (`DisableActor` in that file: low, read as "the
  room is open to the sun and the undead burn");
* Mimic and Ghost palettes blend toward or away from their alternate palette
  (`UpdateActorPalette`, `SceneActorPalette_BeginTransition`).

A class's `update` usually runs `SceneActor_UpdateBehaviorCallbacks` or
`SceneActor_UpdateActiveCallbacks`, which call `onDamage` and `onUpdate`; `onUpdate` steps
the state machine (`stateCallbacks[state]`) and then the current control
(`SceneActorControl_DispatchControl`).

### The state machine

Three bytes of the base, `state`, `phase` and `behavior`, pick one function per frame from
ten tables; a separate "control" (`RoomActor.target`) runs beside it and does the moving and
animating. OBJECT_MODEL "The state machine" has the full description and a worked example.
The defaults installed by `SceneActorBehavior_InstallCallbackTables`:

| `state` (`enum SceneActorState`, `include/link/session/room_actor.h`) | Phase table | Default leaves |
|---|---|---|
| 0 `SCENE_ACTOR_STATE_ACTIVE` | `sDefaultActivePhaseCallbacks`: `SceneActorState_DispatchActionOrYield`, `_DispatchAlertOrYield`, `_DispatchBehaviorOrYield` | phase 0 `sDefaultActionCallbacks`: the fifteen route steps (`SceneActorRoute_UpdateWaitPhase`, `_UpdateAdvancePhase`, ...); phases 1 and 2 empty (classes fill them) |
| 1 `SCENE_ACTOR_STATE_WITHDRAWN` | `SceneActorState_DispatchWithdrawnStep` | `SceneActorControl_EnterTimedState`, `_CountFlaggedFrames`, `_HideOffscreen` |
| 2 `SCENE_ACTOR_STATE_SCRIPTED` | `SceneActorState_DispatchScriptedCommand` | `SceneActorControl_WaitInState`, `_BeginIdleControl`, `_UpdateSavedControlPhase`, `_UpdateTriggerApproach`, `_UpdateTriggerPhase`, `_UpdateCallbackTrigger` |
| 3 `SCENE_ACTOR_STATE_CONTROL_ONLY` | `SceneActorState_OnIdle`, `SceneActor_RunControlAndFallback` | none |

"OrYield" means the active dispatchers move the actor to state 2 when the game pauses
actors (`Engine_PauseBits(0x400)`) or the player override is on.

**Ending a hit reaction.** The reaction handlers that hand the actor back
(`SceneActorPlacement_ResetStateThree`, `_PlayResponseAndResetState`) all do the same four
steps (after setting `motionFlags` 0x20 when `hitReactionFlags` has 0x40000): install `onReaction` as control kind 0x12 (`SceneActorChase_SetControl`), enter
(`SCENE_ACTOR_STATE_CONTROL_ONLY`, 0, 0), clear `ROOM_ACTOR_STATUS_INTERACTING` (0x1000000)
from `statusFlags`, and clear reaction flags 0x9C9 (`& 0xFFFFF636`). The control then runs
alone until it puts the actor back into state 0.

### The Bat, a whole class read end to end

The Bat (category `MONSTER_CATEGORY_BAT`, 0x12) is the one class whose own code lives in
`src/scene/actor/control/` (its init and creator are in `src/monsters/bat.c`). `struct Bat`
(`include/monsters/bat.h`) is the room actor plus 0x68 bytes of flight state, reached through
`RoomActor.context` (`struct Bat *bat = actor->base.context`).

**Placement keywords** (`Bat_Init`): `p` position (the bat sits on the ground below it, `height`
remembers how far above the ground it was placed, and its home `initialPosition` is 0x80
further along its facing), `g` two bytes `attackInterval`
(default 60) and `maxElapsed` (default 3), `E` facing (0 or 0x40), `T` start roosting
(`BAT_FLAG_ROOSTING`, shadow off; without it the bat starts flying, `Bat_RestartFlight`), `S` start hidden.

**Its tables:**

| Table | Installed by | Entries |
|---|---|---|
| state 0 phase 0 (`actionCallbacks`) | `Bat_InstallActionCallbacks` | 0 `Bat_UpdateRoost`, 1 `Bat_TurnToHeading`, 2 none, 3 `Bat_UpdateTakeOff`, 4 `Bat_UpdateRandomDrift` |
| state 0 phase 2 (`behaviorCallbacks`) | `Bat_InstallFlightBehaviors` | 0 `Bat_CirclePlayer`, 1 `Bat_UpdateRetreat` |
| state 2 (`scriptedCallbacks`) | `Bat_InstallScriptedCallbacks` | 0 `SceneActorControl_WaitInState`, 2 `Bat_BeginScriptedWait`, 3 `Bat_UpdateScriptedReturn` |

**The life of a bat:**

| Step | Function | What happens |
|---|---|---|
| roost | `Bat_UpdateRoost` (0,0,0) | hangs (control `Bat_UpdateRoostAnimation`, animation 15) with the shadow off until `contactQuery` (`Bat_TryNoticePlayer`) says the player is within `tracking.limit` and 0x200 vertically |
| wake | `Bat_WakeFromRoost` (`reactionGate`) | `Bat_TryNoticePlayer` set reaction flag 0x80; next frame `SceneActorPlacement_ConsumeCallbackFlag` (from `SceneActor_UpdateActiveCallbacks`, which `Bat_Update` runs) calls the gate, which sets tracking flag 8 and, if still roosting, goes to (0,0,3). `BAT_FLAG_ROOSTING` stays set until the take-off ends. Script command 6 (`Bat_LeaveRoost`) wakes it from a script instead and clears the flag at once |
| take off | `Bat_UpdateTakeOff` (0,0,3) | animation 17 (`Bat_UpdateTakeOffAnimation`), drift outward 4 and up 10 per frame; when the animation ends below `height - 20`, `Bat_RestartFlight` (clears `BAT_FLAG_ROOSTING`). Measured: 14 frames |
| fly | `Bat_RestartFlight`, `Bat_StartCurve` | a curve from the bat to the player (`Bat_SetCurveEndpoints`, `Bat_AdvanceCurve`). Every new curve goes through (0,0,1) (`Bat_TurnToHeading`: face `tracking.heading`) for one frame, then (0,2,0) |
| circle | `Bat_CirclePlayer` (0,2,0) | steer at `curve.position` at the speed `Bat_GetFlightSpeed` gives; at each curve end pick a new point at a random angle 256 units from the player (`gSineTable` is 4096 = 1.0, `>> 4`) |
| retreat | `Bat_UpdateRetreat` (0,2,1), entered only from `Bat_OnAttackHit` | after a bite: back off along curves to random points 512 units from the player (`>> 3`), the attack collider re-armed every `attackInterval` frames (`Bat_UpdateRetreatAnimation`). Once the squared distance `tracking.distance` passes 0xFDE8 (about 255 units), `Bat_ResumeFlight` clears `BAT_FLAG_RETREATING`, the bat hovers 30 frames (`waitTimer`), then dives straight at the player (`Bat_StartCurve`, `BAT_FLAG_DIVING`); `Bat_StartCurve` enters (0,0,1), so `Bat_TurnToHeading` puts it back to circling (0,2,0). Other exit: `Bat_UpdateRetreatAnimation` sets `stepDone` after `maxElapsed` ticks of the player's `facingChangeEffects`, then (0,0,4) |
| drift | `Bat_UpdateRandomDrift` (0,0,4) | fly in a random direction until the motion dies out, then curve to the player again (not seen in the measured run) |
| hit | `Bat_OnBodyHit` (body collider) | the shared contact reaction, then the knockback power is randomized down to at least 20; diving stops |
| its bite lands | `Bat_OnAttackHit` (attack collider) | for palette variants 1 and 12..15 the bat **heals** by the damage dealt (capped at `defaultHealth`) and shows the number; then the attack collider goes off and diving stops; a bat already pursuing (tracking flag 8) retreats ((0,2,1), `BAT_FLAG_RETREATING`; a bite during the retreat still deals damage and turns the collider off, but does not restart the retreat), otherwise it takes off again |
| stagger | `Bat_UpdateStagger` (`onReaction`) | `SceneActorStagger_Begin`, attack collider off; when the displacement ends, curve back to the player |
| defeat | `Bat_UpdateDefeatBlink` (`onDefeat`) | animation 10, blink 30 frames, run `defeatScript`, unlock the bestiary entry, run the drop script, state (1,0,2) |
| reset | `Bat_ResetToHome` (`routeReset`) | back to `initialPosition` with the flight state cleared |
| fade | `Bat_OnVisibilityCommand` (script command), `Bat_UpdateFade` | command 0 fades in, 1 fades out (blink every 4 frames up to frame 19, every 2 up to 29), other values hide at once; sound 0x21E |

**Per frame** (`Bat_OnUpdate`): `Bat_UpdateVisibilityAndHeight` (fade, then
`Bat_UpdateHoverHeight`: a sine bob of `bobPhase`, climbing or sinking 2 per frame toward
260 above the ground, absorbing steps in the floor through `previousGround`), the state
table, the control.

**Measured** (2026-12-14, scene 4148, four bats placed by `place_bat` with keyword 'T': warp
with `tests/scenarios/bat_room.txt`, then `tools/emu/harness` probes on `Bat_OnUpdate` for 1,800
frames with the player standing among them, then swinging): every bat roosted at height offset
220 with `flags` 2; on noticing the player it went (0,0,0) -> (0,0,3) -> (0,0,1) -> (0,2,0) and
cleared `BAT_FLAG_ROOSTING` at the end of the take-off; in flight the height offset settled at
264, `bobPhase` cycled 0..72 in steps of 8, `sway` stayed within -136..308 and `curveProgress`
ran up to 1024 before each new curve. 31 bites landed; each set `BAT_FLAG_RETREATING` and
(0,2,1); 29 ended with `waitTimer` 30 and a dive (`flags` 8), none through (0,0,4). Each of three sword
swings took a bat from 25 health to -116 at once; the defeat ran 62 frames in (3,0,0), then
(1,0,2). `BAT_FLAG_GROUNDED` was never
set.

**Numbers a modder would change** (all in `src/scene/actor/control/`):

| Value | Where | Meaning |
|---|---|---|
| `{2, 3, 4, 6, 7, 9, 10, 12}`, +6 | `sBatFlightSpeeds`, `Bat_GetFlightSpeed` | flight speed by curve progress (`curveProgress >> 7`), +6 while diving |
| 256 + random byte | `Bat_AdvanceCurve` | curve progress per frame (out of 1024) |
| 320, 12 | `Bat_TickSway` | sway limit and step (how far the curve bends) |
| 32 | `Bat_SteerToward` (`bat_flight.c`) | "arrived" distance on x and z |
| 0xFDE8, 30 | `Bat_UpdateRetreat` | squared distance (about 255 units) at which a retreating bat stops, and the frames it hovers before diving |
| `>> 4`, `>> 3` | `Bat_CirclePlayer`, `Bat_UpdateRetreat` | radius of the points it circles (256) and retreats to (512) |
| 20 | `Bat_OnBodyHit` | lowest knockback power after the random reduction (`& 15`) |
| 0x20 x 0x52 x 0x20, 0x20 x 0x2A x 0x20 | `Bat_InitColliders` | body and attack collider sizes |
| 0x200 | `Bat_TryNoticePlayer` | vertical range for noticing the player |

## Collision

Colliders (`struct ContactCollider`, `include/scene/collision/contact_collider.h`) live in
two lists of `gColliderManager`: **sources** (`Collider_Register`, every registered collider)
and **pending** (`Collider_InsertPriorityList`, colliders with flag 0x2000 that ask to be
tested this frame). `PositionQueue_FlushPending` runs `Collision_ProcessPairs(pending,
sources)` once a frame unless the engine is paused. For each pair it skips: shared
`contactFlags` bits (same team), a disabled target (`CONTACT_COLLIDER_DISABLED`), equal
nonzero `collisionId` (the same object), a source without flag 1 against a target with it,
and a 0x1000 source against a target without 0x1000; then `Box_Overlaps` decides. On a hit
both callbacks run (`callback(source, target, owner)`), target first when the source's
`statRewardFlags` has 0x200000.

**The damage formula** (`Collision_CalculateDamageResponse`, called by the callbacks): the
attacker's power (`unknown3C`, at least 1) is the base. Six attribute bits are compared: the
attacker's `reactionFlags & 63`, the defender's weakness (`statRewardFlags & 63`) and
resistance (`reactionFlags & 63`, ignored when the attacker has 0x2000):

| Case | Damage | `costFlags` |
|---|---|---|
| attacker bit 0x40 | 0 | 1 |
| weakness matches | `power + 5 * (power * 5 >> 5)` (about x1.78) | 4 |
| resistance matches | `power - 5 * (power * 5 >> 5)` (about x0.22) | 2 |
| attributed, neither | `power + (power * 5 >> 5)` (x1.16) | 1 |
| no attribute | `power` | 1 |

Both colliders carrying flag 0x100 and facing within 32/256 of a turn of each other (struck
from behind) adds a quarter (`ApplyBackAttackBonus`, `costFlags |= 8`). Then
`ApplyDamageScales`: when the attacker's `damageScale` is not 64 (x1), an attacker whose
`statRewardFlags` is exactly 16 adds `2 * damage * sunLevel / 100` (a solar weapon) and any
other is scaled by its `damageScale`; the defender's `damageScale` scales it again; the result is at least 1. The attacker-bit-0x40
case skips the scales and stays at 0.
`Collision_CalculateElementalResponse` is a second formula (seven bits, x1.25 / x0.75 / x1.5,
power minus the defender's power) used by other callers.

Segment colliders (projectiles) are tested by `Collider_TestSegmentCollision`: a bounding box
first (`Collider_BuildSegmentBounds`), then the segment is clipped against the target box
one axis at a time (`Collider_TestSegmentXAxis`/`Y`/`Z`), and the hit point is stored in
`hitPoint`.

## Terrain

The room floor is a grid of 256-unit cells (`TERRAIN_CELL_SIZE`,
`include/scene/terrain/terrain_collision.h`). Each `struct TerrainCell` has
`shapeAndHeight` (low nibble a height step, high nibble a slope shape), an attribute byte and
16 flag bits (`TERRAIN_CELL_BLOCKS_MOVEMENT` = 0x40). The grid is a script resource
(`Terrain_LoadGridResource`, archive 0xAE1B) or installed directly (`Terrain_SetGrid`).
`Terrain_AreCellsConnected` decides whether a step from one cell to a neighbor is allowed
(same height, slope kinds that meet, the half-cell test with `TERRAIN_CELL_CENTER_OFFSET`);
`Terrain_AdjustBlockedMovement`, `Terrain_MovePoint` and `Terrain_MoveFootprint` slide a
mover along walls.

**Navigation.** `NavMesh_LoadResource` loads archive 0xF63B into `gTerrainMap->navigation`:
meshes of rectangular regions (`struct NavMeshRegion`, cell bounds `minCellX` .. `endCellX`
end exclusive, up to twelve node ids) and a triangular table of node-to-node distances
(`PairTable_Lookup`). `NavMesh_FindRoute` picks the waypoint pair with the shortest distance
between the actor's regions and the target's; `NavMesh_StepTowardTarget` advances;
`NavMesh_SteerCardinal` / `NavMesh_SteerOctant` snap the heading to four or eight directions
when the waypoint is more than 0x30 (or 0x18) off the current heading or the way ahead is
blocked.

**Overlays and modifiers.** `TerrainOverlay_*` keeps a list of actor bodies drawn over the
terrain (`TerrainOverlay_QueueAddActor` from `SceneActorRegistry_LinkActor`);
`TerrainModifiers_*` are script-placed changes to cells.

## Other managers

* **Stimuli** (`scene/collision/stimulus/`, `struct SceneStimulusState`): eight slots of a
  position, a range, flags and a tag, aged every frame (`SceneStimulus_AgeSlots`), posted by
  the player and objects (`SceneStimulus_AddTagged`), found by enemies
  (`SceneStimulus_FindOverlap`); exclusion regions suppress them (`SceneStimulus_IsSuppressedAt`).
* **Sunlit areas** (`scene/areas/`, `struct AreaEffectManager`): up to sixteen scripted
  rectangles (`AreaEffect_AddRectangleFromScript`, keyword `a` with x/z min and max, `n` a
  tag). `AreaEffect_ScaleGainAtPosition` returns 0 when the sun level is 0, and otherwise
  scales the player's gain only when `flags868` bit 1 is set, the position is inside an
  enabled rectangle, or the manager's override is on.
* **The boss slots** (`scene/actor/scene_actors.c`): `SceneActors_Register` / `_GetBySlot`
  give bosses a fixed slot that the shared code (and the Count's `Count_Create`) checks.
* **Script markers** (`SceneActorControl_*` at 0x08066F90): a singleton manager of eight
  sprite slots placed by script (`SceneActorControl_CreateFromScript`, keyword `p` position,
  `r` flip), each run by kind (0 nothing, 1 `SceneActorControl_TickActive`, 2
  `SceneActorControl_TickDeparture`). Their purpose in play is not known yet.
* **The camera** (`scene/camera/`, `struct SceneCameraController`, `gActiveCamera`): the
  kind 6 cutscene receiver (`Camera_DispatchCommands`: reset, snap_to, pan_to, quake,
  follow_player). Two kinds of shaking, both applied by `Camera_UpdateShake` every frame: a
  **shake** (`Camera_RequestShake(strength)` keeps the largest request in `shakeStrength`;
  `Camera_UpdateShake` turns it into `shakeOffsetX/Z = random % strength - strength / 2`, so
  -16..+15 units at strength 32, adds them to `gCamera.position` and clears `shakeStrength`, so
  a shake lasts one frame unless it is requested again; measured in the prologue's Vanargand
  fight, strengths 10, 20 and 50) and a **quake**, a sustained shake (`Camera_SetQuake(target,
  frames, mode)`; from a script, command CAEE `Camera_SetQuakeFromScript` with `-w` target,
  `-f` frames (default 1), `-N` mode (default 0); from a cutscene, camera command 4). Each frame
  `quakeStrength` moves toward `quakeTargetStrength` (`(strength * frames + target) / (frames +
  1)`) while `quakeRampFrames` counts down, and it feeds `shakeStrength`. When the ramp ends,
  mode 0 holds the target and keeps shaking; mode 1 (`quakeStopsAtTarget`) ends the quake and
  zeroes it. `-f 0 -N 1` stops a quake at once. Measured (proc 4412, a door opening in scene
  4408): `-w 32 -f 16` ramps 0 -> 32 over 16 frames, the offsets jitter within +-16, and 160
  frames later `-w 32 -f 15 -N 1` runs 15 more frames and clears every quake member. Bounds commands take two
  ranges, keyword `I` (low) and `A` (high), stored as diagonal limits
  (`Camera_ClampDiagonalPosition`).
* **Pooled actors** (`scene/actor/pooled_actor_*`): the `S` script keyword sets the eight
  collider stats, body power, attack power, knockback, invincibility frames and the reward
  and reaction flags (defaults 10, 50, 20, 10, 0, 0, 0, 0), in the order
  `Actor_InitHitSensor` / `Actor_InitBodyCollider` pass them to the collider setters. No
  script creates this controller (no `chara` command uses `Actor_CreateControllerFromScript`),
  so the keyword is never read in play. "Reward flags" is the tree's name for collider
  `statRewardFlags` (0x34); its readers treat it as the attack's kind bits (the player's
  swing passes 1, the spin attack 0x10; quest barriers break on 0x200; it is the defender's
  weakness in the damage formula), so the name is weak.
* **Attachments** (`ActorAttachment_*`, `docs/ACTOR_ATTACHMENT.md`): a manager of eight
  slots (`struct ActorAttachmentManagerView`, `occupiedMask`). A slot's `inUse` byte is 1 from
  its creator until it is released (cleared with its `occupiedMask` bit by
  `ActorAttachment_TickRemoval`, the end of `_TickRisingSprite` / `_TickSinkingSprite`
  and the part tickers); `ActorAttachment_IsUnavailable` tests it, and
  `ActorAttachment_TickManager` uses it as the index of the per-frame handler (0
  `ActorAttachment_NoOp`, 1 `ActorAttachment_UpdateFollowingOffset`). `ownerId` is the owner's
  body id, the key `ActorAttachment_ReleaseResource` matches (measured: the White Forest
  hounds' names, 0x331D and 0x331E). Sprite heights are world heights (y up) above the
  anchor: `ActorAttachment_TickRisingSprite` draws the sprite at anchor y + `start` +
  `heightDrift` (+25 or +10 a frame) until it stops at anchor y + `rest`;
  `ActorAttachment_TickSinkingSprite` drifts one down by 4 or 3 a frame. Measured: a hound's
  red alert mark (rest 390, start 310) pops up from 591 to 646 in three frames and stays;
  `spriteLinked` is 1 while it is drawn.
  `ActorAttachment_NotifySourceState` plays the source's voice by monster category (ghoul
  song 0xEE, mummy 0xFF unless resource kind 3, golem its variant event sound).
* **Routes** (`struct SceneActorRouteCursor`, `struct SceneActorRoutePoint`): a point is 8
  bytes, x and z (s16), `waitAndFacing` (low byte: the wait in frames, high byte: the facing),
  `attributes` (high nibble: the arrival kind, low nibble: a height offset). The wait phases
  (`SceneActorRoute_UpdateWaitPhase`, `_UpdateTriggeredWaitPhase`) count the cursor's
  `waitTimer` up each frame and call `SceneActorRoute_AdvanceActorPoint` once
  `waitTimer++ >= Route_GetCurrentPointWait`, so a monster stands wait + 1 frames; a point
  whose arrival kind is 1 skips the wait. `Route_AdvancePoint` wraps to point 0 after the last
  point (routes loop) and resets `waitTimer`. Measured: a White Forest hound (scene 4006,
  spawned with proc 1521 on path 0) stood 61 frames at each point of wait 60 and 1 frame at
  a point of wait 0. NPCs read the same byte (`Path_GetPointWait`) and count it down
  (`SceneCharacter_UpdatePathWaitState`); moving platforms and light fixtures use it too.
* **Sunlit area entries** carry a `ContactPosition` and a `DisplaySequenceSprite` (frame =
  the entry's kind, priority 3).

## Unknowns

* `flags868` bits (game state): bit 1 is read here as "the room is open to the sun" from two
  readers; bit 2 gates the spawn-pair record. Bit 0x10 (below) is measured.
* `ContactCollider.unknown3C` is the attack power and `unknown8`, `unknown47` are not named
  yet: renaming them touches monster and boss units owned by other lanes.
* `Bat.unknown3DB`, `unknown3ED`, `unknown404[0x18]` and `clearedPosition` (only ever
  zeroed): no reader in the Bat's code.
* `BAT_FLAG_GROUNDED` has a reader (`Bat_UpdateHoverHeight`) but no writer found, and was never
  set in the measured run.
* The retreat's second exit (`Bat_UpdateRetreatAnimation` -> `stepDone` -> drift (0,0,4)) and
  the fades were not seen in play.
* `Bat_UpdateRetreatAnimation` measures time in ticks of `gPlayers[0]->facingChangeEffects`, a
  player byte whose meaning is open.
* What the script markers at 0x08066F90 are in the game.
* `flags868` bit 0x10 (`GameState_TestWorldFlags(0x10)`, which `MonsterInit_TestWorldFlags`
  wraps) makes terrain cells with flag 0x80 hazardous: `Terrain_AreCellsConnected` refuses a
  step from a ramp onto one, a monster standing on one takes a hit equal to its health
  (`SceneActorMotion_Update`, `SceneActorMovement_UpdateAnimationAndTerrain`), and the
  player's recoil is not allowed to push it onto one (`Player_UpdateRecoil`,
  `Player_UpdateFlinch`). What the cells are in the game is not known. The bit is set by
  script: `scene_set_mode` (proc 864) writes `4 | mode` to `flags868`, and sixteen scene
  procedures pass mode 16 (3938, 3955, 3967, 3972, 3992, 4057, 4100, 4105, 4172, 4212, 4243,
  5227, 5237, 5247, 5577, 5717). Measured: `flags868` is 0x34 in scene 3955 and 0x2C in scene
  4006.
