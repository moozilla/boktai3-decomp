# The object model: how the game builds its things

Tags: #engine #structs #cleanup #actors

What kinds of object the game has, how each is laid out in memory, and where our source
still hides that. Read from the matched C on 2026-11-15 and 2026-11-16; nothing here was
checked by running the game. The task
scheduler itself is in [ENGINE.md](ENGINE.md) section 3.

## The short version

The game is C, but it is object-oriented by hand. There are three families of object, and
they differ in who owns the memory and who calls the update function.

| Family | Memory | Updated by | Examples |
|---|---|---|---|
| **Tasks** | one `Task_Create(list, size)` block, starting with the 0x18-byte `struct Task` | the scheduler, every frame, through `task.update` | the player, every boss, every manager, menus, backgrounds |
| **Registry actors** | one `Heap_Alloc(size)` block starting with a shared base; linked into a manager | the scene-actor registry (itself a task), through function pointers stored in the base | Skeleton, Mummy, Golem, Slime, Bee, Ghost, Crow, Dog, Spider, Mimic, Vorn, Lun, Axe, Ghoul, Bat, Octopus, Tentacle, Ivy |
| **Pool slots** | a fixed array inside a task's block, each slot with an `active` byte | the owning task's update, looping over slots | projectiles, particles, afterimages, breakables, spark effects |

So a "monster" is not a task. A boss is. A bullet is neither: it is a slot in an array
that some task owns.

## Family 1: tasks

`struct Task` (`include/engine/task.h`, included by `engine.h`) is the base class of everything the scheduler runs:
`prev`, `next`, `update`, `destroy`, `id`, `flags`, `list`. A subclass is any struct whose
first 0x18 bytes are that header; its size is the `size` argument to `Task_Create`, and its
"class" is the pair of callbacks given to `Task_SetCallbacks`.

* **The player** is a task. `struct Player` (`include/player/player.h`) begins with
  `struct Task task;` and is created by `Player_Create` (`Task_Create(6, 0xCAC)`).
* **Each boss** is its own task class with a very large body. `struct Nidhoggr`
  (`include/bosses/nidhoggr/nidhoggr_animation.h`) is `struct Task`, a `SceneEventReceiver`,
  then more than 0x66D8 bytes holding 26 parts with their own visuals and colliders. The
  bosses that register in the boss slots share a base instead (below); no boss unit
  touches the registry-actor base.
* **Managers** are tasks that own pools or lists (scene objects, triggers, the registry
  itself). ENGINE.md section 4 lists them.

### The boss base

`struct BossActor` (`include/bosses/boss_actor.h`) is the first 0x174 bytes of every boss
task that registers in the boss slots (`SceneActors_Register`): the task header, the
scene-actor body at 0x48, health, the two state machines (the controller
`actionMode` -> `actionIndex` -> `actionPhase`, and the move `actionState` with its
per-frame `actionCallback`), the hit and target bookkeeping, the scene-message receiver,
the attached effect and the damage registration. The shared boss code in
`src/scene/actor/scene_actors.c` runs it; each boss appends its own members at 0x174.
Every boss struct embeds it as `struct BossActor base`: `struct Count`, `struct Sabata`,
`struct NidhoggrDuel` (Nidhoggr's duel actor), `struct Ratatosk`, `struct HresvelgrTravelActor`,
`struct VanargandPairAttack` (Vanargand's body) and `struct DepartureActor` (his head).
The shared code itself still writes these bytes through `struct StateActor`
(`include/npc/story_character/state_actor.h`), so boss units pass their own pointer where
it expects one. Nidhoggr's main body (`struct Nidhoggr`) is not a slot boss.

## Family 2: registry actors

The room's enemies. Eighteen units link one into the scene-actor registry with
`SceneActorRegistry_LinkActor`, and they all follow one recipe; `Skeleton_Create` and
`Skeleton_Init` in `src/monsters/skeleton/skeleton.c` are a readable example.

### The class

```c
struct RoomActor { ... };                       /* include/link/session/room_actor.h, 0x3D4 bytes */

struct ChaseActor {                              /* include/monsters/chase_actor.h, 0x624 bytes */
    struct RoomActor base;
    struct SceneActorChaseGroup group;           /* route, target placement, pursuit control */
};

struct Skeleton { struct ChaseActor chase; ... };  /* a chase class */
struct Bee      { struct RoomActor base;   ... };  /* a class without the chase layer */
```

* **`struct RoomActor`** is the base: body and position, drawable, the two colliders
  (`colliderA`, `colliderB`), palette, health, the saved control, the methods, the state,
  phase and behavior bytes the shared code steps through, the shadow, and `context` (the
  pointer the methods are called with; `SceneActorRegistry_SetObjectContext(actor, actor, ...)`
  makes it the actor itself in every class read so far).
* **`struct ChaseActor`** adds the chase group: the home route, the target placement, the
  saved pursuit control and the route and turn callbacks the shared chase code drives
  (`include/scene/actor/scene_actor_group.h`). The shared monster code (`MonsterInit_*`,
  `SceneActorReaction_*`, `SceneActorMovement_*`, ...) takes a `struct ChaseActor *`.
* **Classes.** Each class embeds its parent first, so a class pointer is also a parent
  pointer and code passes `&skeleton->chase` where the shared code wants one. agbcc has
  no anonymous members, so a class writes `skeleton->chase.base.health`.

| Class | Parent | Header | Size (`X_Create`) |
|---|---|---|---|
| Skeleton | ChaseActor | `skeleton.h` | 0x74C |
| Vorn | ChaseActor | `vorn.h` | 0x720 |
| Mummy | ChaseActor | `mummy.h` | 0x720 |
| Dog | ChaseActor | `dog.h` | 0x6E0 |
| Golem | ChaseActor | `golem.h` | 0x6B0 |
| Mimic | ChaseActor | `mimic.h` | 0x664 |
| Ghoul | ChaseActor | `ghoul.h` | (other creator) |
| Spider, Octopus, Ivy, Axe | ChaseActor | `spider.h`, `octopus.h`, `ivy.h`, `axe.h` | 0x65C, 0x63C, 0x640, 0xF24 |
| Ghost | RoomActor | `ghost.h` | 0x62C |
| Bee | RoomActor | `bee.h` | 0x490 |
| Crow | RoomActor | `crow.h` | 0x43C |
| Slime | RoomActor | `slime.h` | 0x40C |
| Tentacle | RoomActor | `tentacle_body.h` (its segments start at 0x3D4; the init unit's `TentacleActor` still views it as a ChaseActor) | 0x934 |
| Lun, Bat | RoomActor | `lun.h`, `bat.h` | 0x44C, 0x43C |

Vorn and Mummy share their layout past the chase group (flags at 0x6D4, the route probe
at 0x6F4); shared reaction units read both through one view.

### The methods

`X_Init` fills the base and then installs the methods, function pointers stored in the
base. `MonsterInit_InstallSequenceCallbacks` (`include/scene/actor/scene_actor_init_dispatch.h`)
writes most of them in one call. Named from the code that calls them:

| Member | Called by | Example (Vorn) |
|---|---|---|
| `update` | `SceneActorRegistry_UpdateActors`, every frame | `Vorn_OnRender` (it runs `SceneActor_UpdateBehaviorCallbacks`) |
| `destroy` | `SceneActorRegistry_UpdateActors` / `_DestroyActors`, before the block is freed | `Vorn_OnDestroy` |
| `onMessage` | `SceneActorRegistry_SendToCategory` and the other senders | `SceneActorScript_OnCommand` |
| `onUpdate` | `SceneActor_UpdateActiveCallbacks`, with `context` | `Vorn_OnUpdate` |
| `onDamage` | `SceneActor_UpdateActiveCallbacks`, before `onUpdate` | `SceneActorReaction_ResolvePlacementDamage` |
| `onContact` | the shared contact tests | `SceneActorPlacement_ResetStateThree` |
| `targetQuery` | the shared pursuit code | `SceneActorTarget_ResolvePendingObject` |
| `onStanding`, `onHidden`, `onEntry`, `onAlternateEntry`, `onReaction`, `onDefeat` | the state handlers `SceneActorChase_SetControl` switches to | `Vorn_BeginIdle`, `Vorn_UpdateHiddenRecovery`, ... |
| `defaultReaction`, `contactQuery`, `animationQuery` | the shared reaction and animation code | |
| `stateCallbacks` and the nine phase and behavior tables | the state machine, below | `sVornBehaviorHandlers` in `behaviorCallbacks` |
| `onLanding` | `SceneActorMovement_UpdateAirborne`, when the actor lands | `Slime_PlayPendingSound` |

The slots are typed with the typedefs in `include/scene/actor/scene_actor_components.h`: `update` and
`destroy` are `SceneActorResultCallback` (`s32 (*)(void *actor)`), the six state handlers
`SceneActorAction`, and `onMessage` `SceneActorCommandHandler` (the actor and the script
command, as `SceneActorScript_OnCommand` takes them). A class whose handler takes its own
pointer type (`u32 Bee_Destroy(struct ChaseActor *)`) installs it with a cast to the slot's
type, since the registry calls every class the same way. Still `void *`: `onUpdate`,
`onDamage`, `onContact` and `targetQuery` (typing those four changes which constant
`Axe_Init` keeps on the stack; its installer passes them in as `void *`), and
`defaultReaction`, `routeReset`, `sinkCallback`, `reactionGate`, `onLanding` and the behavior and phase tables.

### The state machine

Every registry actor runs a three-level state machine held in the base. Each frame
`stateCallbacks[state]` runs; with the default tables (`SceneActorBehavior_InstallCallbackTables`,
`src/scene/actor/behavior/`) that entry calls the state's phase table at `phase`, and the
phase entry calls a behavior table at `behavior`. A class replaces only the leaf tables it
needs (its `sXActionHandlers`, `sXAltBehaviorHandlers` (the alert table), `sXBehaviorHandlers`,
`sXReactionHandlers`).

| `state` | Meaning (`enum SceneActorState`) | Phase table | Leaf tables (by `behavior`) |
|---|---|---|---|
| 0 | active: route steps (phase 0), the alert reaction to a found or lost target (phase 1), the class's own behaviors (phase 2); under a pause it yields to state 2 | `activePhaseCallbacks` | phase 0 `actionCallbacks`, 1 `alertCallbacks`, 2 `behaviorCallbacks` |
| 1 | withdrawn: out of the AI and the pause check; a defeated actor is hidden offscreen (behavior 2), Octopus and Ivy wait here to return | `withdrawnPhaseCallbacks` | phase 0 `withdrawnCallbacks` |
| 2 | scripted: scene-event commands; a pause (`Engine_PauseBits(0x400)`) or the player override parks an active actor here | `scriptedPhaseCallbacks` | phase 0 `scriptedCallbacks` |
| 3 | control only: no AI step, only the target control runs (hit reactions, staggers, defeat) | `controlOnlyPhaseCallbacks` (leaf: 0 nothing, 1 a contact test) | none |

Two clocks run beside it. A **state** change (`MonsterInit_SetState`, `SceneActorChase_SetState`,
`SceneActorTerrain_EnterState`) writes `state`, `phase` and `behavior`, zeroes `stateTimer`
and sets `stateEntered`; the behavior step takes `stateEntered` on its first frame
(`SceneActorControl_TakeStateEntry`) to install a control, and counts `stateTimer` up on
the others. A **control** change (`SceneActorChase_SetControl`)
writes `target`, sets `controlEntered`, clears `stepDone` and zeroes `controlFrame`;
`SceneActorControl_DispatchControl` calls `target(actor, controlFrame++)`, the control takes
`controlEntered` on its first frame (usually to pick an animation) and sets `stepDone` when
it finishes, which the behavior step polls to move on. A typical behavior:

```c
void Ghoul_UpdateAttackControl(struct ChaseActor *actor)
{
    if (SceneActorControl_TakeStateEntry(actor))          /* first frame of the state */
        SceneActorChase_SetControl(actor, Ghoul_UpdateDisplacementRecovery, 18);
    if (actor->base.stepDone) {                            /* the control finished */
        Trigger_ConsumePending(actor->base.receiver, 1);
        SceneActorChase_SetControl(actor, actor->base.onStanding, 0);
        SceneActorChase_SetState(actor, 2, 0, 2);
    } else {
        ++actor->base.stateTimer;
    }
}
```

### Base members named from the framework

Named on 2026-12-13 (`notes/read-actorbase_2026-12-13.md` has the evidence per member;
`notes/review/rv-actorbase_2026-12-13.md` the review that corrected seven of them).
Offsets are in `struct RoomActor`; confidence is how sure the name is, not the offset.

| Name | Offset | Type | Meaning | Set by | Read by | Confidence |
|---|---|---|---|---|---|---|
| `findScript` | 0x1F0 | u32 | script run when the actor finds its target (keyword `F`) | `X_Init`, `SceneActorScript_SetPropertiesFromScript` | `SceneActorBehavior_CallFindScript` from the alert reaction (`SceneActorChase_StartFindReaction`: Ghoul, Dog, Mummy, Golem; Vorn's `vonfind.c`; Skeleton rising; Slime) | high |
| `dropScript` | 0x1F4 | u32 | item-drop script run on defeat over plain ground (keyword `I`; spawns pass proc 0x46D, a random drop) | `SceneActorScript_SetPropertiesFromScript` | `SceneActorBehavior_CallDropScript`, Dog, Vorn | high |
| `defeatScript` | 0x1F8 | u32 | script run when the defeat sequence ends (keyword `D`) | `SceneActorScript_SetPropertiesFromScript` | `SceneActorReaction_BeginDefeatBurst`, `_BeginHiddenDefeat`, `Bat_UpdateDefeatBlink`, 10 classes | high |
| `scriptArguments[5]` | 0x1FC | s32 | arguments 3..5 of `defeatScript`/`dropScript` (keyword `G`) | `SceneActorScript_SetPropertiesFromScript` | the defeat and drop script calls | high |
| `onLanding` | 0x240 | callback | called when the actor lands from the air | Slime, Centipede (others 0) | `SceneActorMovement_UpdateAirborne` | high |
| `activePhaseCallbacks` | 0x280 | table | state 0's phase table | `SceneActorBehavior_InstallCallbackTables` | `SceneActorState_DispatchActivePhase` | high |
| `actionCallbacks` | 0x284 | table | state 0 phase 0 leaves: route steps | the same; most classes (`sXActionHandlers`), `Bat_InstallActionCallbacks` | `SceneActorState_DispatchActionOrYield` | high |
| `alertCallbacks` | 0x288 | table | state 0 phase 1 leaves: 0 reacts to a newly found target, 1 waits after losing it (was `alternateBehaviorCallbacks`) | classes (`sXAltBehaviorHandlers`) | `SceneActorState_DispatchAlertOrYield` | high |
| `withdrawnPhaseCallbacks` | 0x290 | table | state 1's phase table | `InstallCallbackTables` | `SceneActorState_DispatchWithdrawnPhase` | high (state meaning medium) |
| `withdrawnCallbacks` | 0x294 | table | state 1 phase 0 leaves: wait to return, count, hide offscreen | `InstallCallbackTables`; Spider, Octopus, Ivy | `SceneActorState_DispatchWithdrawnStep` | high (state meaning medium) |
| `scriptedPhaseCallbacks` | 0x298 | table | state 2's phase table (was `phaseCallbacks`) | `InstallCallbackTables` | `SceneActorState_DispatchScriptedPhase` | high |
| `scriptedCallbacks` | 0x29C | table | state 2 phase 0 leaves: trigger approach and commands | `InstallCallbackTables`; Ghoul, Bee, Ghost, Vorn (`sXReactionHandlers`), stored motion | `SceneActorState_DispatchScriptedCommand` | medium |
| `controlOnlyPhaseCallbacks` | 0x2A0 | table | state 3's phase table (leaves) | `InstallCallbackTables` | `SceneActorState_DispatchControlOnlyPhase` | high |
| `state` | 0x2A8 | u8 | `enum SceneActorState`: which phase table runs | the SetState helpers, reactions, defeat, the registry | `stateCallbacks` dispatch; tests across classes | high |
| `phase` | 0x2A9 | u8 | index into the state's phase table | the SetState helpers | the phase dispatchers | high |
| `behavior` | 0x2AA | u8 | index into the phase's behavior table | the SetState helpers, `SceneActorChase_SetBehavior` | the leaf dispatchers | high |
| `stateTimer` | 0x2AC | u32 | frames in the current state | zeroed by the SetState helpers; counted up by each behavior step | behaviors' timeouts (`> 30`, `> 60`, ...) | high |
| `stateEntered` | 0x2B1 | u8 | set by a state change, taken on the state's first frame | the SetState helpers | `SceneActorControl_TakeStateEntry`, every behavior step | high |
| `controlEntered` | 0x2B2 | u8 | set when a control is installed, taken on its first frame | `SceneActorChase_SetControl`, `SceneActorBehavior_ActivatePendingControl` | controls (`Bat_UpdateFacingAnimation`, `_OnIdle`, ...) | high |
| `animationDurationScale` | 0x2C2 | u16 | frame-duration scale, 0x40 normal, 0x20 twice as fast | route, recovery and chase code (0x40, 0x20, 0x40/3) | `SceneActorTurn_ApplyDuration` (`Anim_SetDurationScale`); Centipede's turn rate | high |
| `controlFrame` | 0x2C8 | u16 | frames the current control has run; its frame argument | zeroed by every control install | `SceneActorControl_DispatchControl` | high |
| `hitResultFlags` | 0x2E6 | u16 | nonzero while a hit resolves: the damage calculation's result (1 normal, 2 resisted, 4 effective, \| 8 from behind), or 1 for a hit that skipped it (was `field2E6`, then `hitCostFlags`) | `SceneActorReaction_HandleColliderContact`, `SceneActorBehavior_ApplyContactReaction`; cleared by the status update | `SceneActorReaction_ResolveDamage` (4: mode 4), the hit-sound code (4: no plain sound), Vorn and Golem (8: stagger) | high |
| `bounceTenths` | 0x2E8 | u16 | vertical speed kept on landing, in tenths (0 stops) | `MonsterInit` 8, then most class inits 2 or 0; Centipede 2 on a hit, 8 on retracting | `SceneActorMovement_UpdateAirborne` | high |
| `spottedObjectId` | 0x304 | s32 | collision id of the player the actor's sensor or attack collider touched this frame; the readers make it the target and count `gGameState->timesSpotted` (the record book's "Spotted", script proc 2288 `gs[0x530]`) (was `counter304`, then `contactObjectId`) | the classes' contact callbacks (Ghoul, Spider, Crow, Slime, Mimic, Dog's `OnSensorContact`, Vorn, Skeleton, Tentacle, Mummy, Golem); zeroed each frame | `SceneActorTarget_ResolvePendingObject`, `SceneActorBehavior_TestSpotted`, Spider, Mimic, Skeleton, Mummy | high |
| `body.positionLink` | 0x50+0x24 | u32 | the owner's `SceneActorPositionLink` (id, &position), set with body flag bit 2 (was `field24`, then `positionTarget`) | `SceneBody_SetPositionLink` (NPC manager's `Actor_InitMotion`), `SceneBody_Init` | none in the shipped game (`SceneBody_UpdateRegistryTask` is empty) | high (what it holds; its use is unknown) |
| `tracking.sightAngle` | 0xDC+0xE | u8 | half-width of the view cone a target must be in (default 0x40) | `MonsterInit` targeting setup (a script value) | `SceneActorContacts_EvaluateCandidate`, Dog | high |

Keyword `A` also gives the body collider's stats: `bodyPower` (0x9E), `bodyAttributes` (0xA2)
and `bodyWeakness` (0xA4), the collider's power, `reactionFlags` and `statRewardFlags`
(`SceneActorCollision_InitBody`; the damage formula reads them, `docs/subsystems/scene.md`).
Keyword `a` fills `attacks`: four records of `power`, `knockback`, `attributes` and
`invincibilityFrames` for the attack collider (`SceneActorCollision_InitAttack`). Measured on a
Crow: body 0, 0x90, 0x20; attack record 0 power 7, knockback 12, invincibility 50.

Still unnamed: `fieldA1` (keyword `X`, one reader), `field3CC` (only cleared), and the
`unknown*` gaps.

### The category

`category` (`enum MonsterCategory`, `include/link/session/room_actor.h`) says which kind of monster
an actor is. Each class's init sets it with `MonsterInit_SetCategory`. The registry
uses it to address actors (`SceneActorRegistry_SendToCategory`), to count living ones
(`SceneActorRegistry_CountLivingByCategory`), and as the key of their animation
profiles (`SceneActorProfiles_FindOrAdd(category, count)`).

| Value | Kind | Set by |
|---|---|---|
| 1 | Mummy | Mummy init |
| 2 | Spider | Spider init |
| 3 | Golem | Golem init |
| 4 | Ghoul (Bok) | Ghoul init |
| 5 | Skeleton | Skeleton init, keyword `-k` (the default); Skeleton_ShedBones drops back to it |
| 6 | Skeleton, guard variant | `-k 6`: Skeleton_TryBeginGuardedAttack, a 60-frame hop timer |
| 7 | Skeleton, armed variant | `-k 7`: Skeleton_TryBeginArmedAttack; also set by Skeleton_UpdateDefeat |
| 8 | Skeleton, further variant | a profile case only. One script computes `-k (local2 & 255)`, so it may pick 8 (low confidence) |
| 9 | Tentacle | Centipede_Init |
| 10 | Mimic | Mimic init |
| 12, 13 | Axe: variant 0, and any other variant (keyword `-t`) | Axe init |
| 14 | Octopus | Octopus init |
| 0x11 | Lun | Lun init |
| 0x12 | Bat | Bat init |
| 0x13 | Crow | Crow init |
| 0x14 | Bee | Bee init |
| 0x15 | Dog | Dog init |
| 0x16 | Slime | Slime init |
| 0x17 | Ghost | Ghost_Init |
| 0x18 | Ivy | Ivy init |
| 0x19 | Vorn | Vorn init |

On the script side only the Skeleton chooses its category. `tools/assets/gcx.py dis`
shows every spawn of command AD03 (スケルトン): five pass `-k 5`, four `-k 6`, three
`-k 7`, and one computes the value. No setter has been found for 0, 0xB, 0xF or 0x10.

### Not members

The props are not registry actors. The wooden crate is one of twelve slots in a
`WoodenCrateManager` (`WoodenCrate_AllocateSlot`), and the floor switch is one of eight
slots on the scene-object list (`FloorSwitch_AllocateSlot`, `SceneBody_GetRegistry`). Both
are family 3. Of the eighteen classes that link into the registry, none is a prop.

## Family 3: pool slots

A pool is `struct Slot slots[N]` inside a task, with a linear scan for a free slot
(`LightFixture_FindFreeSlot`, `SpritePool_*`). Vanargand owns three such pool tasks:
`VanargandProjectilePool`, `VanargandAfterimagePool` and `VanargandAttackPair`, each made
with `Task_Create(9, ...)`. Slots have no header in common across pools.

## What scripts can create

`data/actor_registry.csv` is named as if it listed actors. It is the table of every native
command a GCL script can call, 722 entries keyed by hash. Reading each entry's function:

* 174 create a task directly (`Task_Create`), mostly on lists 8, 11 and 9;
* about 137 only read script arguments and set state;
* the rest are commands on existing systems: `GameState_*`, `Sound_*`, `Inventory_*`,
  `Camera_*`, `MessageWindow_*`, `SaveData_*`, `Weather_*`.

Its `name` column follows `symbols/functions.csv` (regenerated 2026-11-15; 24 callbacks are
still `sub_XXXXXXXX`), and `tools/promote_names.py` refreshes it after each naming batch.

## Where the source hides this (cleanup list)

Each item is a phase-4 cleanup and changes no bytes. Do them in this order; the first
three are small and independent, the last is large and should wait until the phase-3
workers are idle, because it touches most gameplay files.

1. *(done 2026-11-15)* **`data/actor_registry.csv` names.** Regenerate the `name` column from
   `symbols/functions.csv` by callback address, and say in the file's consumers and docs
   that it is the script command table. Keep the file name unless every consumer
   (`tools/`, Studio, `gcl/`) is updated in the same change.
2. *(done 2026-11-15, 94 of 116)* **Task headers spelled as byte arrays.** 116 structs
   began with an anonymous 0x18-byte array (`unk0`, `unknown0`, `pad0`, or `u8 task[0x18]`).
   94 were checked against their creator and now begin with `struct Task task;`. Two are
   not task headers (`PasswordEntry` is a heap block; `ScriptKeyframeEntry` is an element of
   the array inside a task) and 20 have no creator that ties the block to their type yet;
   `notes/object-cleanup_2026-11-15.md` lists them.
3. *(declarations done 2026-11-15)* **`gPlayers` had nineteen declarations**: eight in
   headers (`struct Player *[4]`, the views `AreaEffectPlayer`, `CellGatePlayer` (as a plain
   pointer), `InteractionMarkerPlayer`, `OrbitBackgroundPlayer`, `LevelAdvancePlayer`,
   `ChasePlayer`, and `struct SceneActor *`) and eleven in units (`u8 *[]` four times,
   `void *` once, and six `struct Player *[4]` whose units each defined their own small
   `struct Player`). It is one array of four `struct Player *`, declared once in
   `player.h`; every unit matches with that form. Still open: about 200 sites read it
   through a cast (`(*(u8 **)gPlayers)[0x418]`, `(struct SceneActorChasePlayer *)gPlayers[0]`
   and 21 other view types).
4. *(done 2026-11-15)* **Duplicate boss structs.** `struct Nidhoggr` was defined in its
   header and again in `src/bosses/nidhoggr/Nidhoggr_HidePartWithExplosion.c`, and `src/bosses/nidhoggr/Nidhoggr_ChangeCompletedPartState.c` had a third
   view (`struct BossParts`). One definition, in the header.
5. *(done 2026-11-16)* **The registry-actor base.** It was eleven overlapping views
   (`SceneActorRegistryResetView`, about 2,700 uses; `SceneActorRegistryActor`, about 320;
   the animation, behavior, placement, terrain-collision and gate views; private copies in
   units). Now it is `struct RoomActor` and `struct ChaseActor` with the classes embedding
   them (family 2 above), and the method slots are named (most are typed). Every step was
   byte-identical for every dependent unit. Two scripts redo it on another branch:
   `tools/retype_fields.py --steps tools/retype/room_actor.txt` rewrites the accesses that
   no longer compile, and `tools/fold_views.py HEADER CLASS UNIT:VIEW` folds a unit's private
   view into its class. Still open:
   * Every class has a header now, but some views remain. Axe has six: AxeColliderBlock
     declares the colliders as arrays of two, and the trail views need types that only their
     units define. Ivy has two. The Bat's flight code (`src/scene/actor/control/bat_flight.c` and the
     `Bat_*.c` units beside it) reads `struct Bat` through `RoomActor.context`.
   * Views that do not fold as they are: `VornRetreatContext` and `MummyCheckpointContext`
     (they read a flags word through a bitfield), `GolemSlideContext` (it reads 0x680
     unsigned, `GolemBody` signed), `GolemCombatResetContext` (byte arrays over two
     positions), `DogApproachContext` (reads inside the bite collider), and nine Skeleton
     views. Five of those are the parameter types of functions that `skeleton.h` declares
     with `struct ChaseActor`; three read 0x6E0..0x6EC as words.
   * Code that takes a `struct ChaseActor *` but only reads the base, and the non-chase
     classes' code (Bee, Crow, ...), should take `struct RoomActor *`.
   * About 300 casts to `struct ChaseActor *` and 21 to `struct RoomActor *` remain.
6. **Studio.** Once 1 to 5 land, the actor browser can show the three families and, for
   registry actors, the subclass size, variant list and installed methods.

## Open questions

* *(answered 2026-12-13)* The slot bosses share `struct BossActor` (above); Nidhoggr's
  main body does not.
* What the task header's byte at +0x16 is (ENGINE.md guesses a scope or priority).
* Whether the 174 task-creating commands fall into a few sub-families by list index
  (8 = scene objects, 11 = menus and fades, 9 = backgrounds and triggers) cleanly enough
  to label in Studio.
