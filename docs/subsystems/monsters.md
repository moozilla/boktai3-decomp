# Monsters: how the game builds and runs its enemies

Tags: #monsters #actors #structs #readability

The room's ordinary enemies, `src/monsters/` (the bosses are in `docs/bosses/`). Written on
2026-12-13/14 from the matched C by the read-monsters lane; nothing here was measured in the
emulator unless a section says so, so names chosen from reading are provisional. Lane note:
`notes/read-monsters_2026-12-13.md`. The general object model is `docs/OBJECT_MODEL.md`.

## Three kinds of monster object

A monster is not built on the boss base (`struct BossActor`, `include/bosses/boss_actor.h`):
measured with `tools/struct_views.py`, no monster shares more with it than the 0x18-byte task
header, and the registry monsters not even that. There are three bases.

| Kind | Memory | Base | Who runs it | Classes |
|---|---|---|---|---|
| Registry monster | `Heap_Alloc` block linked by `SceneActorRegistry_LinkActor` | `struct RoomActor` (0x3D4, `include/link/session/room_actor.h`), often inside `struct ChaseActor` (0x624, `include/monsters/chase_actor.h`) | the scene-actor registry task, through methods stored in the base | Skeleton, Vorn, Mummy, Dog, Golem, Mimic, Ghoul, Spider, Octopus, Ivy, Axe (ChaseActor); Ghost, Bee, Crow, Slime, Lun, Bat, Tentacle/Centipede (RoomActor) |
| Armor | one `Task_Create(8, 0x1134)` | `struct SceneCombatActor` (`include/monsters/armor/scene_combat_actor.h`): task, a `NavMeshRoute` at 0x18, the body at 0x3C | its own task update | the sixteen Armor kinds |
| Fixed task monster | one `Task_Create(8, size)` each | a copied template (below), no shared C type | each class's own task update | wind, vulcan and plasma cannons, Garmr statue, statue, Axe Armor, Dragon Puppy, Poison Hand, Popbud, Screamer, Muspell head, Ooze, pollen flowers |

Where the shared component types sit, which is why no boss prefix fits: `SceneActorBody` is at
0x48 in BossActor, 0x50 in RoomActor, 0x3C in SceneCombatActor and 0xC0 in the fixed monsters;
the message receiver is at 0x118 in BossActor and 0x0C in RoomActor. No monster calls the boss
code (`SceneActors_Register`, `SceneActors_Initialize`).

### The fixed-monster template

Seven classes (AxeArmor, GarmrStatue, DragonPuppy, PoisonHand, Statue, the plasma cannon's
`OrangeSpineActor`, Popbud's `PinkSpineState`) lay out their first 0x11C bytes identically:

| Offset | Member | Type |
|---|---|---|
| 0x00 | task | `struct Task` |
| 0x18 | age (frames alive) | u32 |
| 0x1C | initialPosition | `struct ContactPosition` |
| 0x24 | sprite | display sprite (0x2C) |
| 0x50 | graphics | `struct ContactSwarmGraphics` |
| 0x6C | collider | `struct ContactCollider` |
| 0xC0 | body | `struct SceneActorBody` |
| 0x108 | update | the current state function |
| 0x10C | sequence | `struct DisplaySequenceState` |

Ooze and the pollen flower drop `age`, the Screamer has three colliders and the Muspell head
two, the vulcan cannon puts its body at 0x1C, and the wind cannon is a slot in a
`FanCannonManager` pool with no task header. Every class has its own copy of each routine
(`X_Create`, `X_InitializeFromScript`, `X_InitCollider`, `X_ApplyHitReaction`,
`X_RecordDefeat`, `X_Destroy`) and the shared calls take members, so the code proves a copied
template rather than a common type. These classes were not taken by this lane yet.

## The registry monsters' behavior model

Every registry monster runs the same three-level machine held in `RoomActor` (details and
tables in `docs/OBJECT_MODEL.md`, "The state machine"):

* `state` (`enum SceneActorState`: 0 active, 1 withdrawn, 2 scripted, 3 control only) picks a
  phase table; `phase` picks a behavior table; `behavior` picks the leaf the class supplies
  (its `sXBehaviorHandlers`, `sXAltBehaviorHandlers` (alert) and `sXActionHandlers`).
* A behavior installs a **control** (`SceneActorChase_SetControl(actor, fn, kind)`), the
  per-frame motion or animation routine, and waits for its `stepDone`.
* Each class's `X_Init` reads the placement script keywords, sets `category`
  (`enum MonsterCategory`) and installs the methods (`update`, `destroy`, `onUpdate`,
  `onDamage`, ...).

The class sections below name each family's tables as enums in the family header
(`enum XBehavior`, `enum XAction`, `enum XControlKind`, ...).

## Families

Sections in order of how many hard functions each family had. The second pass (after Spider) added Crow, Mimic, Ghoul, Bat, Bee and Sword. Families not yet taken:
the
fixed task monsters.


### Armor

The Armors are the walking suits of armor met as mid-bosses and dungeon guards: Bronze and Iron
early, the elemental Earth, Cloud, Flame and Frost Armors (each with a stronger "+" second
encounter), the Black Knight and the Dual Armor that switches element mid-fight. All sixteen
kinds are one task type, `struct SceneCombatActor` (0x1134 bytes,
`include/monsters/armor/scene_combat_actor.h`), created by `Armor_Create` (`Task_Create(8, ...)`)
and set up by `Armor_InitFromScript`. Enums live in `include/monsters/armor/armor_ai.h`.

#### Creation and script keywords

`Armor_InitFromScript` reads the placement script:

| Keyword | Field | Default | Meaning |
|---|---|---|---|
| `p` x y z | `body.position` | 0x480, 0x100, 0x480 | start position |
| `d` | `heading` | 0 | facing (0x40 steps) |
| `t` | `kind` | 0 | `enum ArmorKind` (below) |
| `l` | `maxHealth`, `health` | 5000 | |
| `s` | `maxGuardHealth`, `guardHealth` | 3000 | refilled by the guard action |
| `b` | `guardThreshold` | `l` / 2 | below this the armor breaks off |
| `A`, `D` | `attack`, `defense` | 0 | |
| `E` | `rewardId` | 0 | experience on defeat (`Player_AddExperience`) |
| `S` | `contactHundredths` | 0 | |
| `e`, `f`, `m` | `defeatScript`, `contactScript`, `attackScript` | 0 | scripts run on defeat, on the hit after the armor breaks, and by the scripted attack |
| `i` | `ARMOR_FLAG_HIDDEN` | off | start invisible |

Every Armor starts with `ARMOR_FLAG_ARMORED | ARMOR_FLAG_SCRIPTED`, in `ARMOR_BEHAVIOR_INTRO_HOLD`:
it stands in its entrance pose until the scene sends message 0 (`Armor_Update`) or command 14
(`Armor_ApplySceneCommands`), then plays `ARMOR_ACTION_INTRO` with a per-kind sound
(`ActorController_UpdateArmorAnimationTransition`).

#### Kinds

The kind picks the decision routine (`sArmorTypeUpdateCallbacks`, `Armor_DispatchTypeUpdate`),
the Monster Book entry (`sArmorBestiaryEntryByVariant`, `Armor_FinalizeDefeat`) and the number of
launchable parts (`Armor_InitFromScript`). Placements use only kinds 0-9, 11, 12 and 13
(docs/BUGS.md D6).

| Kind | Armor | Decision routine | Parts |
|---|---|---|---|
| 0 | Bronze | `Armor_DecideBronze` | 0 |
| 1 | Iron | `Armor_DecideIron` | 0 |
| 2, 3 | Earth, Earth+ | `Armor_DecideEarth`, `Armor_DecideEarthPlus` | 1, 3 |
| 4, 5 | Cloud, Cloud+ | `Armor_DecideCloud`, `Armor_DecideCloudPlus` | 1, 2 |
| 6, 7 | Flame, Flame+ | `Armor_DecideFlame`, `Armor_DecideFlamePlus` | 3 |
| 8, 9 | Frost, Frost+ | `Armor_DecideFrost`, `Armor_DecideFrostPlus` | 3 |
| 10 | Black Knight (unused) | `Armor_DecideBlackKnightUnused` | 3 |
| 11 | Black Knight | `Armor_DecideBlackKnight` | 2 |
| 12, 13 | Dual, Dual+ | `Armor_DecideDual(Plus)`: the Flame routine, then Frost | 3 |
| 14, 15 | Dual reversed (unused) | `Armor_DecideDual(Plus)Reversed`: Frost, then Flame | 3 |

The Dual Armor's switch is `ARMOR_BEHAVIOR_FORM_CHANGE` (`Armor_BehaviorFormChange`): pose, fade
to white, `SceneCombatActor_ResetAttackMode` (kinds 12, 13) or `SceneCombatActor_ResetDefenseMode`
(14, 15) sets `ARMOR_FLAG_SECOND_FORM` and the other stats, `Armor_BindPaletteBanks` swaps palette.

#### The three-level AI

Each frame `Armor_Update` drains scene messages, then runs three levels in order:

| Level | Field | Table | Dispatcher | Started by |
|---|---|---|---|---|
| decision | `kind`, scratch `state` (0x1120) | `sArmorTypeUpdateCallbacks` | `Armor_DispatchTypeUpdate` (skipped once `ARMOR_FLAG_DEFEATED`; scene commands instead while `ARMOR_FLAG_SCRIPTED`) | - |
| behavior | `behavior`, `behaviorPhase`, `behaviorCounter` | `sArmorBehaviorCallbacks` | `Armor_DispatchBehaviorUpdate` | `ActorController_SetBehavior`, `ActorController_SetBehaviorIfFinished` |
| action | `action`, `actionPhase`, `actionReady`, `actionCounter` | `sActorControllerActionCallbacks` | `ActorController_UpdateAnimation` (skipped while the game is paused) | `DirectionalActor_TryBeginState`, `Armor_TryStartAction`, `ActorController_ForceAction` |

A phase of `ARMOR_PHASE_DONE` (0xFF) means finished. `SetBehavior` restarts only a different or
finished behavior; `SetBehaviorIfFinished` waits for the current one. `TryBeginState` needs
`actionReady` and a different or finished action; `TryStartAction` needs only `actionReady`;
`ForceAction` always starts. Starting an action disables attack collider 0 and clears
`ARMOR_FLAG_GUARDING`. `Armor_DispatchBehaviorUpdate` clears `circleDelay` outside the four
circling behaviors and counts `behaviorCounter` up after the behavior ran.

Behaviors (`enum ArmorBehavior`, handlers `Armor_Behavior*`):

| Group | Behaviors | What they do |
|---|---|---|
| idle, intro | IDLE, IDLE_RELEASED, INTRO_HOLD, INTRO | stand; entrance |
| walk to the player | APPROACH (_SLOW, _FAST, _FASTER, _SCATTER, _TRAIL) | `ActorController_UpdateTargetMovement(actor, pace, gait)` |
| circle | CIRCLE (_SCATTER, _FAST, _FASTER) | `Armor_CirclePlayer`: aim one eighth of a turn around the player, 3072 out when within 512, else 768; strafe; approach directly for `circleDelay` frames (120) after a wall |
| face and strike | FACE_AND_SWING, FACE_AND_SLAM, FACE_AND_SLAM_FORWARD, SPIN, CHARGE, GLIDE | turn to the cardinal direction of the player, then the attack action |
| run | FACE_AND_RUN(_SCATTER), FACE_RUN_AND_SLIDE, AXIS_CHASE(_FAST), SIDESTEP, RETREAT | `Armor_FaceAndRun` runs until `ARMOR_FLAG_BLOCKED`; `Armor_ChaseAlongAxes` runs along x or z and turns when 0x200 past |
| parts | LAUNCH_PARTS, DROP_PARTS, PROJECTILE_PAIR, SCRIPTED_ATTACK | pose with a flash, then `SpriteColliderGroup_ActivateParts`, `Armor_QueueFallingParts`, `Armor_SpawnPairedProjectiles` or `attackScript` |
| guard | GUARD, GUARD_HOLD, GUARD_SILENT, GUARD_BLOCK | raise the guard (`ARMOR_FLAG_GUARDING`, guard health refilled); GUARD_BLOCK is a hit taken on the guard, then GUARD_HOLD |
| hit, defeat | FLINCH, FLINCH_CRITICAL, KNOCKED, BREAK_ARMOR, DEFEAT, DEFEAT_BREAK_APART | flinch from an unguarded (or critical) hit; shed the armor (clears `ARMOR_FLAG_ARMORED`); `Armor_FinalizeDefeat` |
| scene | SCRIPTED_TURN, SCRIPTED_VISIBILITY, FORM_CHANGE | scene commands 1 and 13; the Dual switch |

Actions (`enum ArmorAction`, 51 entries) are walks and turns at four paces (normal 2/3, slow
20/21, fast 23/24, faster 39/40), runs, strafes, the attacks (`ARMOR_ACTION_SWING` sets its
collider on frames 4-5, `ARMOR_ACTION_SPIN` sweeps it round, `ARMOR_ACTION_SLAM` shakes the
camera and bursts particles), poses, guards and the defeat animations. Each picks one of four
animations by `((heading + 0x60) >> 6) & 3`.

#### Hits

`Armor_ReceiveColliderContact` turns the Armor toward the hit and picks the reaction. While
`ARMOR_FLAG_GUARDING`: a critical hit gives `ARMOR_BEHAVIOR_FLINCH_CRITICAL`; any other hit comes
off `guardHealth` first (`ARMOR_BEHAVIOR_GUARD_BLOCK`, health takes half, or the element table of
the "+" kinds decides), and when `guardHealth` reaches 0 the armor breaks
(`ARMOR_BEHAVIOR_BREAK_ARMOR`). Unguarded, it flinches (`ARMOR_BEHAVIOR_FLINCH`, or
`_CRITICAL`). Then health drops: `ARMOR_BEHAVIOR_DEFEAT` at 0; an armored Armor whose health falls
below `guardThreshold` also breaks; then `Armor_UpdateBehaviorAfterContact`.
`Armor_TrySidestepOnContact` (a collider callback) sidesteps the Cloud Armors (unarmored) and the
Black Knight (armored), at most every 300 frames.

Measured (Bronze Armor, recipe `pilot-sealed-prison-bronze-armor`, 360 health, guard 180): the
fight ran INTRO_HOLD (flags `ARMORED | SCRIPTED`) -> INTRO -> APPROACH (walk from 2,170 units to
380) -> FACE_AND_SLAM; the first sword hit gave FLINCH (23 frames, `ARMOR_FLAG_RECOIL`), then
GUARD; eleven hits on the guard each gave GUARD_BLOCK (10 frames, health -8, guard -16) and
GUARD_HOLD; the hit that took the guard below 0 gave BREAK_ARMOR (`ARMOR_FLAG_ARMOR_BROKE` set,
`ARMORED` cleared) at 240 health, above the threshold. Unarmored it alternated APPROACH,
FACE_AND_SWING and FACE_AND_SLAM_FORWARD, losing 16 per hit, and at 0 ran DEFEAT
(`ARMOR_FLAG_DEFEATED`) for 70 frames before the task ended.

#### Parts

Earth, Cloud, Flame, Frost, the Black Knight and the Dual Armor carry up to three launchable
parts, `struct ArmorLaunchGroup parts` (0xB58; `include/monsters/armor/armor_part_queue.h`). Each
`struct ArmorLaunchPart` (0x1E4) has a sprite, an attack collider (0x48), a body collider (0x9C),
health, and an `update` callback swapped by its motion chain; `Armor_UpdatePart` runs the queued
`enum ArmorPartAction`: stretch out, orbit, spin, return, approach the player (the spinning
approach in `spinning_approach.c`), flash out, or fall (`Armor_InitPartDescent`).

#### Numbers for modders

- Health 5000, guard 3000, break threshold half the health unless the script says otherwise.
- Circling radius 3072 near (within 512) and 768 far; a wall gives 120 frames of direct approach.
- The sidestep cooldown is 300 frames. Past 300 frames of `state.full.cycleTimer`, with a part
  not yet out (`Armor_IsSequenceIncomplete`), `Armor_DecideFlame` drops its parts
  (`ARMOR_BEHAVIOR_DROP_PARTS`).
- Experience is `rewardId`; the Monster Book entry is 9838 + the table value (text ids 9890-9902).

#### Unknowns

- `fieldB34` is only cleared; `ARMOR_FLAG_SPRITE_MODE` sets an AnimSprite flag (0x200) of unknown
  meaning; the halfwords of the 0x1120 block mean different things per kind (only Bronze and Iron
  have a proven second reading, the saved position).
- `Armor_BehaviorScriptedVisibility` decrements
  `behaviorCounter` while the dispatcher increments it, so a nonzero delay from scene command 13
  never runs out (not verified in play).
- `Armor_DestroySpriteColliders` removes each part's sprite and body collider but not its attack
  collider (whether that leaks is not checked).

### Vorn (category 0x19)

`struct Vorn` (`include/monsters/vorn/vorn.h`, 0x720 bytes) embeds `struct ChaseActor` first;
its own fields start at 0x624. Source: `src/monsters/vorn/` (original files `voncom.c`,
`vonthk.c`, `vonact.c`, from their `__FILE__` strings). The Vorn is a thief: its grab takes
an item from the player's bag and it runs away with it.

#### Creation and script keywords

`Vorn_Create` → `Vorn_Init`, which reads these keywords from the placement script:

| Keyword | Reader | Field | Meaning |
|---|---|---|---|
| `'x'` | `Vorn_ReadDelayedScript` | `delayedScript`, `delayedScriptDelay` | a script run once, N frames after creation |
| `'d'` | `Vorn_InitStolenItem` | `eatScript` | run when it eats stolen food, with its position and the item id |
| `'P'` | `Vorn_ReadFleeDuration` | `fleeDuration` | default 300 (written to `fleeTimer`, which nothing reads) |
| `'s'` | `Vorn_ReadHiddenStartOptions` | `startHidden`, `lastActorScript` | 1: start hidden (state 3, shadow off); otherwise a script for when it is the last actor |
| `'h'` | `Vorn_Init` | `uphillRouteId` | route for the uphill detour (-1 none) |
| `'T'` | `Vorn_Init` | `axis` | side-step direction (0: -x, 1: +x) |
| `'S'`, `'C'` | `Vorn_Init` | | hide, palette |

#### The theft

1. `Vorn_BeginGrab` (control 0x10) enters state 0 phase 2, the class behavior table entry 0,
   `Vorn_UpdateGrab`. That runs `Vorn_UpdateGrabSwing` (control 0x22, sound 0x1D0): the
   collider `attackCollider` is placed in front of the Vorn (`Vorn_PlaceGrabCollider`) on
   animation frames 3 and 4. `Vorn_UpdateGrab` then sets `grabCooldown` = 120.
   `Vorn_CanGrab` (`SceneActor_IsFacingNearbyTarget`) refuses while it counts down
   (`Vorn_TickGrabCooldown`).
2. A hit calls `Vorn_OnGrabContact` → `Vorn_StealRandomItem`. That picks a random bag slot
   (`InventorySlot_PickRandom`), flies the item from the player to the Vorn
   (`FloatingItemEffect_Spawn`) and clears the slot. Slot, item id and packed state go to
   `stolenSlot`, `stolenItem` and `stolenItemState`.
   * Spoiled food (`enum VornItem`: Rotten Fruit 2, Rotten Meat 5, Bad Mushroom 14) returns 0,
     and `eatPending` is set.
   * Anything else returns 1 and plays sound 0x1CE.
   * Either way it then flees: `Vorn_BeginFleeWithItem`.
3. Spoiled food: once at rest, `Vorn_TryBeginEating` starts action 24 with control 0x29,
   `Vorn_UpdateEating`. On frame 3, `Vorn_EatStolenItem` runs `eatScript`, forgets the item,
   clears `VORN_RUN_WITH_ITEM` and plays sound 0xD6. `Vorn_UpdateAfterEating` then chooses
   the next mode.
4. On defeat, `Vorn_UpdateDefeat` → `Vorn_CallDropScript` passes `stolenItem` (-1 none) to
   the drop script.
5. Scripted command 9 (`Vorn_ScriptedTakeSolarFruit`) takes the Solar Fruit (item 13) with
   `Vorn_StealSolarFruit`.

#### Run modes (`runFlags`, `enum VornRunFlag`)

| Bit | Name | Set by | Cleared by |
|---|---|---|---|
| 0x1 | `WITH_ITEM` | `Vorn_BeginFleeWithItem` | `Vorn_EatStolenItem`, `Vorn_UpdateRestAnimation` |
| 0x2 | `AT_REST` | `Vorn_UpdateRunRoute` at the route's end | every new run |
| 0x4 | `EVADING` | `Vorn_BeginEvade` (after a hit) | `Vorn_ResumeRouteAfterReaction` |
| 0x8 | `UPHILL` | `Vorn_TryUphillRoute` | hit, `Vorn_ClearRouteResumeFlag`, side-step end |
| 0x10 | `RETREATING` | `Vorn_SelectRetreatRoute` | `Vorn_ResumeRouteAfterReaction` |
| 0x20 / 0x40 | `RETREAT_STARTED` / `_ARRIVED` | `Vorn_UpdateRetreatRun` | as above |

`VORN_RUN_ANY_MODE` (0x1D) is the shared "already running" test.
`Vorn_ResumeRunMode` (`SceneActor_DispatchContextAction`) restarts whichever mode is set,
checking in order: with item, evading, retreating.

#### Actions (`enum VornAction`, `sVornActionHandlers` 15–24)

| # | Handler | Does |
|---|---|---|
| 15 | `Vorn_UpdateRunRoute` | run along the flee or evade route; at a corner go to 16; at the end set `AT_REST` |
| 16 | `Vorn_UpdateRunTurn` | turn at a corner, back to 15 |
| 17 | `Vorn_UpdateRestAnimation` | rest animation after 10–41 frames (`Vorn_PlayDelayedRestAnimation`), then flee again |
| 18 | `Vorn_WaitForSideStep` | the side step after the uphill detour: waits for `Vorn_UpdateSideStep` (`sideStepDuration`, 240 frames), then back to patrol |
| 19 / 20 | `Vorn_UpdateUphillRun` / `Vorn_UpdateUphillTurn` | uphill detour to `uphillPosition`, then side step (`Vorn_UpdateSideStep`) |
| 21 / 22 | `Vorn_UpdateRetreatRun` / `Vorn_UpdateRetreatTurn` | run to the retreat cell |
| 23 | `Vorn_UpdateFaceAfterRetreat` | face the player, then `Vorn_UpdateHoldRange` |
| 24 | `Vorn_UpdateAfterEating` | after eating: choose evade, grab or retreat |

Controls while stopped:
* `Vorn_UpdateFleeRest` (0x23): waits up to 120 frames (`restTimer`) or until the player is
  within squared distance 0x18FFF.
* `Vorn_UpdateEvadeWatch` (0x25): `nearTimer` and `farTimer` at squared distances 0x38400,
  0x19000 and 0x90000.
* `Vorn_UpdateHoldRange` (40): keeps between `minimumDistance` 0x10000 and `maximumDistance`
  0x90000 (squared) and runs in when `Vorn_CanGrab`.

#### Group behavior

* While evading, a Vorn sends category message 6 (`Vorn_BroadcastPosition`); it sends
  message 7 when the evade ends (`Vorn_SendMessage`). `evadeAnnounced` tracks this.
* Other Vorns latch `otherVornEvading` (`Vorn_OnOtherVornEvading`,
  `Vorn_OnOtherVornEvadeEnd`). When hit, such a Vorn retreats instead of evading
  (`Vorn_SelectHitRecovery`).
* The evading Vorn calls out with sound 0x1CF every 60 frames, and drops a stimulus at the
  player (`Vorn_TickSound`, `evadeCallTimer`).
* When it is the only living actor: every 240 frames, a 96/256 chance to run
  `lastActorScript` (`Vorn_TryLastActorScript` → `Vorn_UpdateLastActorScript`, frame 14).

#### Measured

Recipe `pilot-white-forest-vorn-dark-fang` (scene 4043) cut where the Vorn appears, then the
player stood still for 4,000 frames; `pilot-vorn-3984-fight` for hits (`probemem` on
`Vorn_OnRender`). Patrol is state 0 phase 0 behaviors 0, 1, 2, 6 and 7 (route advance and
completion). Twice the Vorn took the detour on its own: `runFlags` `UPHILL` (8) set with
behaviors 19/20 for 330-370 frames (x 1,961 -> 2,769; the ground stayed at y 256, so "uphill" is
the script's name for the route, not a measured slope), then behavior 18 for 242 frames standing
still (control 0x26), then `UPHILL` cleared and patrol resumed. A sword hit set `EVADING` (4),
ran behaviors 15/16 under control 0x25 (`Vorn_UpdateEvadeWatch`), and `AT_REST` (2) was added at
the route's end. The theft (grab, `stolenItem`, eating) did not happen in these runs and is
unmeasured.

#### Numbers a modder would change

| Number | Where |
|---|---|
| Flee duration 300 (keyword `'P'`) | `Vorn_ReadFleeDuration` |
| Cooldowns of 60 frames: flee, evade, retreat | `Vorn_BeginFleeWithItem`, `Vorn_BeginEvade`, `Vorn_SelectRetreatRoute` |
| Grab cooldown 120 | `Vorn_UpdateGrab` |
| Rest animation: every 120 frames, 66/256 chance | `Vorn_TryRestAnimation` |
| Uphill tries: every 120 frames, 66/256 chance | `Vorn_TryUphillRoute` |
| Side step: 240 frames, facing 0x40, a destination 160 units along x (measured: the Vorn stood still) | `Vorn_UpdateSideStep` |
| Spoiled-food item ids | `enum VornItem` |

#### Unknowns

* `field6D6` and `vector6E0` are only ever cleared.
* `unknown68E`, `unknown6A0`, `unknown6C2`, `unknown6D2`, `unknown6EA` and `unknown6EE` have
  no Vorn reader.
* `retreatRequests` is counted and never read.
* `restAnimationRetries` is always 0 (docs/BUGS.md D33).
* The `ChaseFlags40`, `VornResponseFlags` and `VornRetreatFlags` views of `runFlags` and
  `motionFlags` remain for the match.

### Skeleton

Source: `src/monsters/skeleton/` (skeleton.c, skeleton_main.c, skeleton_rise.c,
scene_actor_approach.c, Skeleton_UpdateDefeat.c); header `include/monsters/skeleton/skeleton.h`.

`struct Skeleton` (0x74C bytes) embeds `struct ChaseActor chase`, which embeds `struct RoomActor`.
The Skeleton fields after the chase base are the action flags (`enum SkeletonActionFlag`), the
body and attack colliders, the distance thresholds, the attack cooldowns and the script-read
values below. Four pads are still unread (`unknown6DA`, `unknown6EC`, `unknown700`, `unknown74A`).

#### Creation and script keywords

`Skeleton_Create` allocates and clears the struct, then calls `Skeleton_Init`. On failure it
calls `Skeleton_Destroy` and frees it. `Skeleton_Init` reads these keywords:

| Keyword | Read by | Effect |
|---|---|---|
| `k` | Skeleton_Init | category: 5 plain (default), 6 guard, 7 armed, 8 scripted (`MONSTER_CATEGORY_SKELETON*`) |
| `E` a b | Skeleton_ReadDefeatOptions | `downedExperience` = a (awarded when downed), `defeatExperience` = b (awarded on final defeat) |
| `d` mode delay [opt] | Skeleton_ReadDefeatOptions | mode 1 = START_DOWNED+HOLD_REVIVAL, 2 = IMMEDIATE_DEFEAT, 3 = all three; `revivalDelay` = delay; if opt is present, it sets `downedOption` and HAS_DEFEAT_PARAM |
| `P` c0 c1 c2 c3 r | Skeleton_ReadAttackCooldowns | `attackCooldownFrames[0..3]` (contact, windup, multi-hit, unused) and `attackRestFrames` |
| `x` id n | Skeleton_ReadCallScript | `callScriptId` and `callLimit`. Skeleton_CountHitForCallScript runs the script once `callCount` reaches n |
| `S` | Skeleton_Init | nonzero: start hidden (SceneActorPlacement_HideActor) |
| `p` x y z dir ... | Skeleton_Init | only with HAS_DEFEAT_PARAM: starting position and facing for the knocked flight |

The `-k` variants differ in three places:
- **Attack choice.** Skeleton_SelectAttackByTargetAngle dispatches to Skeleton_TryBeginContactAttack
  (plain), Skeleton_TryBeginGuardedAttack (guard) or Skeleton_TryBeginArmedAttack (armed).
- **Ranges.** Skeleton_InitVariantMotion sets squared distances:
  - plain: near = 80000, far = `tracking.range`
  - guard: near = 85535, far = range, alert = 102400
  - armed: near = range*6/10, far = range, alert = 102400
- **Shape and drops.** Skeleton_UpdateFacingColliders sizes the attack box per category; the
  guard's box is 180×84 on the 0/2 quadrants. Skeleton_UpdateDefeat drops the guard's or the armed
  variant's equipment as a sprite projectile (sequence 0 or 4).
- **Scripted (8).** Skeleton_Init sets motion flag 0x800, which keeps the actor out of
  Skeleton_UpdateFacingColliders.

Category-specific animations: Skeleton_UpdateProfileForCategory and
Skeleton_SelectStanceAnimations (alert or calm idle/walk sequences by motion flags 0x280).

#### Start states (end of Skeleton_Init)

| Condition | Control (kind) | Result |
|---|---|---|
| HAS_DEFEAT_PARAM | Skeleton_BeginKnockedFlight (0x3D) | flies from the `p` position, then lands downed |
| START_DOWNED | Skeleton_UpdateDownedWait (0x39) | lies downed from the start |
| otherwise | standing control from MonsterInit_GetStandingControl | normal route |

#### Tables

Behavior table, phase 2 (`sSkeletonBehaviorHandlers`, installed by Skeleton_SetReactionControlTable):

| # | `enum SkeletonBehavior` | Handler | Cooldown field |
|---|---|---|---|
| 0 | CONTACT_ATTACK | Skeleton_RunContactAttack → Skeleton_TickContactAttack / Skeleton_TickArmedContactAttack | contactAttackCooldown |
| 1 | WINDUP_ATTACK | Skeleton_RunWindupAttack → Skeleton_TickWindupLunge (`lungeSpeed`, decays in Skeleton_TickDecayingLunge) | windupAttackCooldown |
| 2 | MULTI_HIT_ATTACK | Skeleton_RunMultiHitAttack → Skeleton_TickMultiHitAttack | multiHitAttackCooldown |
| 3 | HOMING_BURST | Skeleton_RunHomingBurst | — |
| 4 | TARGET_APPROACH | Skeleton_UpdateTargetApproach | — |

After an attack, Skeleton_RestAfterAttack holds for `attackRestFrames`.
Skeleton_UpdateVisibilityAndCooldowns ticks the cooldowns every frame.

Alert table (`sSkeletonAltBehaviorHandlers`, installed by Skeleton_SetAttackControlTable):
Skeleton_UpdateRiseRecovery, Skeleton_UpdateDelayedArrival.

Action table (`sSkeletonActionHandlers`): the shared SceneActorRoute_* route steps, followed by
Skeleton_UpdateProbeApproach (15), Skeleton_UpdateEntryPhase (16) and
Skeleton_UpdateEntryRecoveryPhase (17).

Script commands (`sSkeletonScriptCommands`):

| # | Handler | Effect |
|---|---|---|
| 0–5 | the shared SceneActor* commands | restore, hide, show, resume, route start, target reset |
| 6 | Skeleton_ReviveFromScript | ends the downed wait |
| 7 | Skeleton_BeginStationaryPursuit | pursues in place; `stationaryPursuitCooldown` = 360 |
| 8 | Skeleton_HandleVisibilityRequest | arg 0 shows, nonzero hides (SHOW/HIDE/KEEP_HIDDEN flags, sound 0x21E) |

#### Down, revival and defeat

- **When health runs out** (Skeleton_UpdateDefeat):
  - A killing hit (hit attributes 0x100017), or IMMEDIATE_DEFEAT, records the final defeat
    straight away: drop script, `defeatExperience`, bestiary entry, defeat counts.
  - Otherwise the Skeleton goes down: control Skeleton_UpdateDownedWait (0x39), health 1, award
    `downedExperience`.
  - RESTORE_ARMED turns the category back into armed (7).
- **Downed wait** (Skeleton_UpdateDownedWait): every 10 frames it tries Skeleton_TrySink, which
  sinks the Skeleton into a pit or water cell and leads to Skeleton_SinkThenDefeat. It revives
  once `elapsed > revivalDelay`, unless HOLD_REVIVAL is set or `revivalDelay > 19999`. Either of
  those means it never revives on its own; a delay over 19999 also awards the defeat at once.
- **Hurt.** Skeleton_UpdateReactionTransition holds the hurt pose until frame 0x5F, then hands off
  to Skeleton_RestoreAfterHurt (control 13), which plays the restore pose and sound 0x3AE.
- **Evasive hop.** Skeleton_TryEvadeOnContact calls Skeleton_BeginEvasiveHop (control 0x38) when
  Skeleton_CanEvadeTarget holds: the player is close, facing the Skeleton, and the Skeleton is
  standing still. The cooldown is 60 frames for the guard, 120 for the others.

#### Modder numbers

| What | Where |
|---|---|
| Attack ranges (80000, 85535, 102400, range*6/10) | Skeleton_InitVariantMotion |
| Attack box sizes per category and quadrant | Skeleton_UpdateFacingColliders |
| Cooldowns and rest | script `P`, else the struct defaults |
| Revival delay, never-revive threshold 19999 | script `d`; Skeleton_UpdateDownedWait |
| Experience | script `E` |
| Hop cooldown 60/120 | Skeleton_BeginEvasiveHop |
| Stationary pursuit 360 frames | Skeleton_BeginStationaryPursuit |
| Walk speed per animation frame | Skeleton_GetStepSpeed |
| Dropped-equipment sprite (0xD45E, script 0x1DC3) | Skeleton_UpdateDefeat |
| Palette range 0x13C–0x146 | Skeleton_Init |

#### Unknowns

- `downedOption` (third `d` value): stored, and no reader found in the family.
- `attackCooldownFrames[3]` / `unsetAttackCooldown`: read from `P`, and no attack uses it.
- Motion flags 0x800, 0x1800, 0x2000 and 0x4000 (0x4000 skips the rewards in
  Skeleton_UpdateDefeat) have no shared names yet.
- Control kinds 13, 16, 0x38: only 0x39 and 0x3D have Skeleton names.
- Pads 0x6DA, 0x6EC, 0x700, 0x74A.

### Axe (`src/monsters/axe/`)

The Axe is a floating axe that hovers at player height, vanishes and reappears elsewhere
on its home route, and picks one of five attacks from cooldowns and its health. (This
section does not cover the Axe Armor, which is a fixed task monster.) Its class struct is
`struct Axe` (`include/monsters/axe/axe.h`, 0xF24 bytes), which embeds a `ChaseActor`
(0x624). After that come the palette transition, four afterimage `trail` slots, the
black/red/white/flash effect palettes, the thrown-axe image (`trail*`), the second axe of
the twin attack (`twin*`, `orbit*`), the cooldowns and the attack flash.

#### Creation and script keywords (`Axe_Init`, `Axe_InitAttackCooldowns`, `Axe_ReadScriptOptions`)

| Keyword | Read by | Meaning |
|---|---|---|
| `-t N` | `Axe_Init` | variant (`Axe.variant`), capped at 1. Variant 0 uses a sequence sprite (0x5291/0x3F72); other variants use a tile widget (0xCB05). It also picks the Bestiary entry in `Axe_UpdateDefeat`. |
| `-p X Y Z` | `Axe_Init` | spawn position; also sets `groundHeight` from the terrain cell |
| `-w N` | `Axe_Init` | route id (`routeId`, default -1), used by `Axe_PickRelocationPoint` |
| `-P a b c d` | `Axe_InitAttackCooldowns` | `attackDelays[0..3]`: what the slam/spin, lunge, throw and twin cooldowns restart from (missing = 0) |
| `-O a b c d e f` | `Axe_ReadScriptOptions` | `trailAngleDecay` (6), `returningTrailSpeed` (12), `delay` (60), `turnStep` (3), `relocationDelay` (60), `twinSplitFrames` (30) |
| `-S N` | `Axe_Init` | non-zero: spawn hidden (`SceneActorPlacement_HideActor`) |

`halfHealth` = health / 2. `threeQuarterHealth` = health - health / 4.

#### State 0, phase 0: actions (`sAxeActionHandlers`, `enum AxeAction`)

| # | Handler | Role |
|---|---|---|
| 0 HOVER | `Axe_Hover` | waits, then goes to the CIRCLE action after 60 frames |
| 1 DRIFT | `Axe_Drift` | adds `driftMotion` to the body motion and halves it every 4 frames (`Axe_BeginMoveToPosition`) |
| 2 PURSUE | `Axe_UpdatePursuit` | closes on the player |
| 3 CIRCLE | `Axe_UpdateHealthPacedMotion` | default after an attack: moves at a pace set by health, calls `Axe_PickAttack`, or vanishes (`Axe_UpdateVanish`) |
| 4 RELOCATE | `Axe_UpdateCollapsePhase` | vanishes and relocates |

#### State 0, phase 2: attacks (`sAxeBehaviorHandlers`, `enum AxeBehavior`)

`Axe_PickAttack` decides, in this order:
1. Health ≤ `halfHealth` and twin cooldown 0: TWIN.
2. Slam/spin cooldown 0 and the player tracked: if the heading is within 41 of 0xA0, SPIN; otherwise SLAM.
3. Health ≤ `threeQuarterHealth`: LUNGE if its cooldown is 0, else THROW if its cooldown is 0.

Each attack sets an `AXE_FLAG_*_ATTACK` bit; `Axe_FireAttack` uses that bit to pick the
colliders' attack entry. The odd behavior after each attack waits for `stepDone` and then
returns to the CIRCLE action.

| # | Handler | Control chain (control kind) | Flag |
|---|---|---|---|
| 0/1 | `Axe_RunSpinAttack` / `Axe_EndSpinAttack` | `Axe_UpdateFadeOut` (0x22) | SPIN 0x400 (entry 1) |
| 2/3 | `Axe_RunSlamAttack` / `Axe_EndSlamAttack` | `Axe_TiltRotation` 0x31 → `Axe_RecoverRotation` 0x32 → `Axe_FinishRotation` 0x33 → `Axe_ResetRotation` 0x34 | SLAM 0x200 (entry 2) |
| 4/5 | `Axe_RunLungeAttack` / `Axe_EndLungeAttack` | `Axe_UpdateTargetWindup` 0x35 → `Axe_UpdateTargetLunge` 0x36 → `Axe_FinishRotation` | LUNGE 0x800 (entry 2, double power) |
| 6/7 | `Axe_RunThrowAttack` / `Axe_EndThrowAttack` | `Axe_UpdateTrailFadeIn` 0x27 → `Axe_UpdateReturningTrail` 0x28 → `Axe_SettleRotation` 0x29; red afterimages, attack flash | THROW 0x1000 (entry 0) |
| 8 | `Axe_RunTwinAttack` | `Axe_UpdateTwinSplit` 0x2A → `Axe_UpdateTwinAppear` 0x2B → `Axe_UpdateTwinOrbit` 0x2C | `twinFlags` |
| 9/10 | `Axe_FollowDeceleratingRoute` / `Axe_FollowAcceleratingRoute` | nine `routePoints` around the player | — |

Every attack ends with the vanish chain: `Axe_UpdateVanish` 0x23 (squash; `AXE_FLAG_VANISHING`,
then `AXE_FLAG_HIDDEN`) → `Axe_WaitToRelocate` 0x24 (`relocationDelay` frames, then
`Axe_PickRelocationPoint`) → `Axe_UpdateReappear` 0x25.

#### Twin attack (`axe_contact.c`, `actor_phase.c`)

The twin splits off 256 units west (`twinOrigin`) over `twinSplitFrames` frames, flickers
in, and then circles a shared `orbitCenter` with the axe (`Axe_UpdateTwinOrbit`). The
radius grows from 128 by 8 per step up to 512 (`AXE_TWIN_ORBIT_WIDE`), while the center
drifts toward the player at most 4 angle units per frame. Hitting the twin
(`Axe_OnTwinBodyContact`, `AXE_TWIN_HIT`) sends it to `Axe_UpdateTwinSpinAway`. When the
axe is hit three times while orbiting (`Axe_OnBodyContact`), the twin goes to
`Axe_UpdateTwinFlash` → `Axe_UpdateTwinBlinkOut`.

#### Measured

`pilot-axe-3998-fight` (900 health; `probemem` on `Axe_OnRender`): SLAM first (flag 0x200,
controls 0x31 -> 0x32 -> 0x33 -> 0x34), then the vanish chain (0x23 with `VANISHING`, 0x24 with
`VANISHING | HIDDEN`, 0x25); at 504 health (below three quarters, slam cooldown running) LUNGE
(flag 0x800, controls 0x35 -> 0x36, `FLASH_RISING` then `FLASH_ACTIVE`); at 372 (below half)
TWIN (controls 0x2A, 0x2B, 0x2C, 0x2E; `twinFlags` 1); a last LUNGE, then defeat (state 3,
control 0x11). The cooldown of each attack restarts when it begins.

#### Effects

- `Axe_UpdateAttackFlash`: sets color 1 of `flashPalette` to 0/16/24/31 in steps of 10 frames, rising while `AXE_FLAG_FLASH_RISING` is set. Requests are `flashStartRequest`, `flashStopRequest` and `flashResetRequest`. `Axe_UpdatePulseFlash` is the 7-step pulsing variant.
- `Axe_BeginPaletteTransition` / `Axe_UpdatePaletteTransition`: a 16-color fade in 8.8 fixed point.
- `Axe_UpdateScreenShake`: `shakeFrames` frames at `shakeStrength`.
- `Axe_EmitMotionTrail` / `Axe_EmitTrailSprite`: four afterimages, every `trailSpacing` frames.
- Sounds: 0x169 spin whoosh, 0x16B vanish, 0x16C reappear, 0x16D/0x16F flash, 0x1E3/0x1E5 slam and lunge, 0x13E hit.

#### For modders

- Cooldowns: `-P`. A value of 0 means the attack is ready again as soon as it ends.
- Pacing: `-O` (`delay` 60, `relocationDelay` 60).
- Thresholds: the twin attack comes at ½ health, the lunge and throw at ¾ health.
- Orbit: radius 128→512, speed 4→16.

#### Unknowns

- `routePoints` has no writer in this tree, so behaviors 9 and 10 may never run.
- Unknown fields: `unknownA37`, `unknownC90`, `unknownCA2`, `unknownCAA`, `unknownE42`, `unknownE50`, `unknownEA5`, `unknownECC`, `unknownEB3`.
- `twinStartAngle` has no writer.
- Action names HOVER and CIRCLE are provisional.
- State 1 (defeat, `Axe_UpdateDefeat`) and state 3 (`Axe_UpdateDamageSpin`) use shared registry numbering and are still literals.

### Mummy

Sources: `src/monsters/mummy/` (mummy.c, mummy_entry.c, Mummy_ResumeSavedRouteAfterAnimation.c);
header `include/monsters/mummy/mummy.h`. The Mummy is a chase monster that throws bombs. Close in it
leaps at the player; farther off it lobs one to three bouncing bombs, then waits for them to go
off. It shares Vorn's chase layout and the shared route handlers (actions 0-13).

#### Object

`struct Mummy` (0x720 bytes, registry category 1) embeds `struct ChaseActor chase` (RoomActor
base plus SceneActorChaseGroup). Its own block is at 0x6CC:

| Member | Off | Meaning | Written by |
|---|---|---|---|
| maxBombSpeed | 0x6CC | upper clamp on the first bomb's speed | Mummy_Init (keyword 'B', default 20) |
| bombFuse | 0x6CE | fuse of the first bomb, in frames | Mummy_Init (keyword 'B', default 180) |
| bombCooldown | 0x6D0 | frames before the next attack | Mummy_UpdateBombThrow (fuse + 30), Mummy_CountDownBombTimers |
| straightRouteCooldown | 0x6D2 | 240 after a straight walk | Mummy_RequestStraightRoute |
| bombDodgeCooldown | 0x6D4 | 30 after a dodge | Mummy_StepAwayFromBomb |
| bombWait | 0x6D6 | frames until the thrown bombs have gone off | Mummy_UpdateBombThrow |
| leapDistance | 0x6D8 | tracking.range * 3 / 10 | Mummy_Init |
| initialTrackingRange, initialTrackingX | 0x6DC, 0x6E8 | written once, never read | Mummy_Init |
| flags | 0x6F2 | enum MummyFlag | see below |
| routeProbe, destination | 0x6F4.. | probe and goal of the gate pursuit | Mummy_UpdateProbeNavigation |

`enum MummyFlag`: DODGING_BOMB 0x400, ENGAGED_WALL_PLAYER 0x800, FOLLOWING_AFTER_THROW 0x1000,
INVESTIGATING 0x4000. Mummy_ClearRouteFlagsOutsidePlayerRoute drops the first and third (BUSY_ROUTE)
whenever the control is not MUMMY_CONTROL_PLAYER_ROUTE.

#### Creation and script keywords

Mummy_Create allocates and clears the object and calls Mummy_Init, which frees it again if Mummy_Init
fails. Mummy_Init does the following:
- builds the body collider (0x20 x 0x80 x 0x20, raised 0x80) and the attack collider
  (0x20 x 0x64 x 0x20) in Mummy_InitCollision, using Mummy_OnBodyCollision and Mummy_OnAttackCollision;
- sets profile 1 (Mummy_InitProfile);
- installs the three tables (Mummy_SetActionTable, Mummy_SetAlertTable, Mummy_SetBehaviorTable)
  and the group callbacks: routeChoiceControl = Mummy_UpdateRecoveryWait, fallback =
  Mummy_TryStimulusRoute, contact = Mummy_SelectMovementResponse;
- reads the keywords below.

| Keyword | Effect |
|---|---|
| 'S' (0x53) | spawn hidden (SceneActorPlacement_HideActor) |
| 'B' (0x42) | two halfwords: maxBombSpeed (default 20), bombFuse (default 180) |
| shared | SceneActorTerrain_ReadScriptParameters, MonsterInit_ReadInitialMode (mode bit 4 starts hidden, status 0x2000) |

#### Tables

| Table | Address | Entries |
|---|---|---|
| action (enum MummyAction) | sMummyActionHandlers | 0-13 shared route handlers; 12 Mummy_UpdateProbeNavigation (gate pursuit), 14 Mummy_ResumeDelayedRoute, 15 Mummy_WaitReplaceResponse, 16 Mummy_FollowPlayerRoute, 17 Mummy_TurnOnPlayerRoute, 18 Mummy_StandOnPlayerRoute |
| alert | sMummyAltBehaviorHandlers | 0 Mummy_ReactToFoundTarget, 1 Mummy_WaitAfterLosingTarget |
| behavior (attacks) | sMummyBehaviorHandlers | 0 Mummy_RunLeapAttack, 1 Mummy_RunBombThrow |

#### Attack state machine

| Step | Function | What happens |
|---|---|---|
| ready? | Mummy_IsAttackReady | target within leapDistance (leap any time) or bombCooldown is 0 |
| choose | Mummy_SelectAttack | tracking.distance < leapDistance: behavior 0 (leap); else behavior 1 (throw) |
| leap | Mummy_RunLeapAttack → Mummy_UpdateLeap (control MUMMY_CONTROL_LEAP = 3) | MUMMY_ANIM_ATTACK, Actor_InitLaunchVelocity toward the target, sound 0x101 |
| throw | Mummy_RunBombThrow → Mummy_UpdateBombThrow (control 0x26) | MUMMY_ANIM_ATTACK; at sequence frame 4 Mummy_ThrowBombVolley; bombWait = bombFuse, bombCooldown = bombFuse + 30 |
| after throw | Mummy_UpdatePlayerRoute (control 0x27) | stands until bombWait expires, dodging (Mummy_TryDodgeBomb), then pursues again |
| timers | Mummy_CountDownBombTimers, Mummy_CountDownStraightRouteCooldown | count down once per frame unless motion flag 0x40 (paused) |

**Bomb volley** (Mummy_ThrowBombVolley):
- Bomb count: paletteOffset 0 throws 1 bomb, 1 throws 2, anything else throws 3. The variant palette therefore sets the difficulty.
- Release point: 200 above the body.
- Speed divisor: picked by height difference, in steps of 256 (15, 20, 23, 27, 34).
- Speed: the larger of |dx| and |dz| to the target, / divisor, clamped to 10..maxBombSpeed.
- Aim: straight at the target if it lies within 28 of the facing quadrant, otherwise straight ahead.
- Each later bomb: speed × 1.4 and fuse × 4/5.
- Spawn: BouncingBomb_Spawn, whose sixth argument is the fuse.

**Dodge** (Mummy_TryDodgeBomb):
- When BouncingBomb_GetNearbyHeading reports a bomb nearby, Mummy_StepAwayFromBomb walks to the first open neighbor (Mummy_FindOpenNeighborCell), trying the cell behind the Mummy first.
- Sets DODGING_BOMB; the cooldown is 30 frames.

#### Other behavior

- **Stimulus** (Mummy_TryStimulusRoute, the group fallback): steps when a noise overlaps the Mummy:
  1. Unless already following one (control.timer 180), set INVESTIGATING.
  2. Try Mummy_TryTargetPlayerOnWall.
  3. Otherwise walk to the stimulus cell.
- **Player against a wall** (Mummy_IsPlayerAgainstWall, Mummy_OnAttackCollision): player status bit 8 is
  set by Player_UpdateObjectPush and Player_UpdateTerrainSidestep. Attack contacts against such a player are ignored unless
  ENGAGED_WALL_PLAYER is set.
- **Straight walk** (Mummy_RequestStraightRoute): walks to the last open cell in the facing quadrant, at most once
  per 240 frames.
- **Burn** (Mummy_UpdateBurnDamage, Mummy_ApplyBurnHit): while group->burnTimer runs, every 40 frames deals
  1 << activeParts damage; when it ends, Mummy_UpdateRecoveryWait plays MUMMY_ANIM_BURN_END, then
  Mummy_ResumeSavedRouteAfterAnimation holds MUMMY_ANIM_RECOVER for 60 frames.
- **Down and defeat**:
  - Mummy_UpdateDowned plays MUMMY_ANIM_COLLAPSE; Mummy_UpdateDeath plays DOWNED_END (reaction flag 0x10 at frame 40, done after 60).
  - Mummy_UpdateDefeat hides the drawable and spawns explosions (Mummy_SpawnDefeatExplosions), runs the defeat script, then MUMMY_ANIM_DEFEAT.
  - Mummy_UpdateHiddenRecovery and Mummy_UpdateRevival rise from hiding.

#### Measured

`pilot-axe-3998-fight` passes a Mummy in 3998 twice (`probemem` on `Mummy_OnInteractionUpdate`;
fuse 180 and speed cap 32 from its script). Close in (squared distance 11,764 and 70,772) it
leapt (phase 2 behavior 0, control 3); at 149,000-189,000 it threw (behavior 1, control 0x26):
`bombWait` 180 and `bombCooldown` 210 (fuse + 30), then actions 16/17/18 under control 0x27 with
`FOLLOWING_AFTER_THROW`, and each dodge set `DODGING_BOMB` with `bombDodgeCooldown` 30.

#### Numbers a modder would change

| Number | Where |
|---|---|
| bomb speed cap 20 and fuse 180 | keyword 'B', or the defaults in Mummy_Init |
| leap range 3/10 of tracking range | Mummy_Init |
| attack cooldown fuse + 30 | Mummy_UpdateBombThrow |
| bombs per variant, ×1.4 speed, ×4/5 fuse, min speed 10, height divisors | Mummy_ThrowBombVolley |
| dodge cooldown 30 | Mummy_StepAwayFromBomb |
| straight-walk cooldown 240 | Mummy_RequestStraightRoute |
| burn tick 40 frames | Mummy_UpdateBurnDamage |
| colliders | Mummy_InitCollision |

#### Unknowns

- The player status bit 0x200 hit in Mummy_OnAttackCollision: a fixed one-point hit with a 30-frame response on the Mummy itself. Its purpose is unknown.
- What 'against a wall' (player bit 8) means in play. Confidence is low.
- initialTrackingRange, initialTrackingX and counter6EE are written but never read here.
- The bytes unknown624[0xA8] and unknown6E0.
- Action slots 0-11 are shared, and only some of them carry enum names.
- The purpose of Mummy_UpdateFindPause (mummy_entry.c), which is named from its role in the alert path.

### Dog (Hound, Ice Dog, Hound+, Hot Dog)

Source: `src/monsters/dog.c`, `include/monsters/dog.h`. Actor sprite D635. `struct Dog`
(0x6E0 bytes) embeds a `struct ChaseActor` (the shared chase base, 0x624 bytes), so a Dog
runs on the same route, gate and reaction machinery as the other chase monsters; the Dog's
own code is the attacks, the rush and the retreat.

#### Variants

`base.paletteOffset` picks the variant (`enum DogVariant`). Names come from the Monster Book
mapping in `Bestiary_GetEntryForActor` and the D635 entry list in `tools/assets/actors.py`
(medium confidence).

| palette | variant | attacks | footprints |
|---|---|---|---|
| 0 | Hound | leap | no |
| 1 | Ice Dog | leap, ice breath | yes |
| 2 | Hound+ | leap | no |
| 3 | Hot Dog | leap, fire breath | yes |

`Dog_IsAttackReady` and `Dog_SelectTargetAction` test `DOG_VARIANT_HOUND`/`HOUND_PLUS` to
skip the breath. `Dog_GetStepSpeed` spawns footprints on walk frames 1, 5 and 7 for the
elemental dogs. `Dog_SpawnBreathMote` and `Dog_UpdateBreathBlast` pick the ice or fire effect.

#### Creation and script keywords

`Dog_Create` allocates the actor; `Dog_Init` reads the placement script:

| keyword | fields | default | meaning |
|---|---|---|---|
| `P` | `leapCooldownFrames`, `breathCooldownFrames` | 200, 320 | frames before the leap / breath can repeat |
| `Y` | `rushLeapRangeSquared` (squared on read), `rushInterval`, `rushIntervalChasing` | -, 640, 640 | the rush: leap range and frames between rushes |
| `d` | `itemDamagePercent` | 50 | damage scale for items thrown at it |
| `S` | - | - | start hidden |

Ranges set in `Dog_Init` (squared units): leap and chase 0x40000 (512), breath 0x38400 (480,
elemental dogs only), retreat 0xFFFF (255). Palette: `MonsterInit_ReadPalette(0x273, 0x192)`.

`Dog_Init` also installs the callbacks: `Dog_Update` (per frame), `Dog_GetStepSpeed`
(animation step query), `Dog_UpdateCardinalTurn`, `Dog_PlayWalkAnimation`,
`Dog_PlayStandAnimation`, `Dog_OnHidden`, `Dog_UpdateContactRecovery` (hit reaction),
`Dog_UpdateDefeat`, `Dog_UpdateDowned`, `Dog_ResumeAfterReaction`, `Dog_UpdateTargetGate`
(reaction gate), `Dog_ChooseReactionBehavior` (contact), `Dog_RestoreRoute`,
`Dog_UpdateTurnSequence`, and the colliders through `Dog_InitColliders`.

#### State machine

`base.state` 0 runs one of three tables chosen by phase:

| phase | table | installer | indexed by |
|---|---|---|---|
| 0 | `sDogActionHandlers` | `Dog_InstallActionTable` | `enum DogAction` |
| 1 | `sDogAlertHandlers` | `Dog_InstallAlertTable` | 0 `Dog_ReactToFoundTarget`, 1 `Dog_WaitAfterLosingTarget` |
| 2 | `sDogBehaviorHandlers` | `Dog_InstallAttackTable` | `enum DogBehavior` |

Actions 0-13 are the shared route steps (`SceneActorRoute_*`, `SceneActorReaction_UpdateContactRoute`).
The Dog's own:

| action | function | what it does |
|---|---|---|
| 14 | `Dog_BeginDelayedRouteRecovery` | wait, then rejoin the route |
| 15 RUSH | `Dog_RushPlayer` | run at the player (`Dog_UpdateRun`); leap when within `rushLeapRangeSquared` |
| 16 ROUTE_TO_MARK | `Dog_RouteToMarkedPosition` | route to where the player stood (`leapTarget`) |
| 17 RETREAT | `Dog_RunRetreat` | run to the cell `Dog_SelectRetreatDirection` chose |
| 18 TURN_THEN_RETREAT | `Dog_TurnThenRetreat` | finish a turn, then action 17 |
| 19 TURN_TO_TARGET | `Dog_TurnTowardTarget` | face the player after a retreat |

Choosing (`Dog_UpdateTargetGate`, every gate tick while the player is tracked): if an attack
is ready (`Dog_IsAttackReady`), `Dog_SelectTargetAction` starts the leap (Hounds, or anyone in
leap range) or the breath (elemental dogs in breath range); otherwise
`Dog_SelectRetreatOrChase` retreats (in retreat range) or chases. Losing the player sends it
to phase 1 idle.

The rush is a timer, independent of the attacks: `Dog_TickRushTimer` counts `rushTimer` down
from `rushInterval` (or `rushIntervalChasing` while running), sets `DOG_FLAG_RUSH_DUE` and
switches to action 15. It counts only while the Dog walks its route (control kind 0 or 1, no
blocking motion flag), so a Dog that is fighting never rushes: measured, the timer sat at 600
through two fights.

#### Attacks (phase 2)

| behavior | entry | controls (kind) | collider |
|---|---|---|---|
| 0 LEAP | `Dog_UpdateLeapAttack` | `Dog_UpdateLeapWindup` (0x22) → `Dog_LeapTowardTarget` (0x23) → `Dog_UpdateLeapLanding` (0x24) | bite, attack slot 1 |
| 1 BREATH | `Dog_UpdateBreathAttack` | `Dog_UpdateBreathCharge` (0x25, 30 frames of motes) → `Dog_UpdateBreathBlast` (0x26, live frames 13-23, sound 0x3A5) | wide box, slot 2 |

Each attack sets its cooldown from the `P` values; `Dog_TickAttackCooldowns` counts both down.
`DOG_FLAG_BREATH` moves the attack collider to 512 units ahead with the wide box
(`Dog_UpdateCollisionBounds`).

Measured (`white-forest-axe-defeat`, four Dogs, two Hot Dogs; `probemem` on
`Dog_OnAuxiliaryUpdate`): LEAP ran controls 0x22 -> 0x23 -> 0x24 and reloaded `leapCooldown` (50
from this room's script); BREATH set `DOG_FLAG_BREATH`, charged 31 frames under 0x25, blew under
0x26 and reloaded `breathCooldown`. Between attacks the Dog ran actions 18/17 with
`RETREATING`, and on arrival action 19 with `RETREAT_DONE` added. The Hounds (palette 0) never
breathed.

#### Flags (`Dog.flags`, `enum DogFlag`)

| bit | name | set by | cleared by |
|---|---|---|---|
| 1 | RUSH_DUE | `Dog_TickRushTimer` | the same, on starting the rush |
| 2 | BREATH | `Dog_UpdateBreathAttack` | `Dog_UpdateLeapAttack` |
| 4 | RETREAT_DONE | `Dog_RunRetreat` on arrival | `Dog_UpdateRetreatRun`, `Dog_WaitUntilAttackReady` |
| 8 | RETREATING | `Dog_RunRetreat` on entry | attacks, `Dog_ResolvePendingObject`, losing the player |

#### Defeat and items

`Dog_UpdateDefeat` plays animation 10, then `Dog_UpdateDefeatBlink` (0x27) blinks it out and
`Dog_RunDropScript` runs the drop script with the stolen item (`stolenSlot/Kind/Parameter`).
`Dog_UpdateDowned` → `Dog_UpdateGetUp` handle a knockdown.

#### Numbers a modder would change

* Cooldowns and rush timing: script `P` and `Y`, defaults in `Dog_Init`.
* Ranges: the constants in `Dog_Init`.
* Leap speed and arc: `Dog_LeapTowardTarget` (`Dog_SetPlanarVelocity`, `Actor_InitLaunchVelocity`).
* Breath timing and reach: `Dog_UpdateBreathCharge`, `Dog_UpdateBreathBlast`, `Dog_UpdateCollisionBounds`.
* Walk and run speed per frame: `sDogStepSpeeds`.

#### Unknowns

* `unknown6AA[2]`; what `turnClockwise` and `turnDelay` steer beyond `Dog_TickTurnDelay`.
* The 0x75/0x82/0x87 line numbers passed to the response state ("dogcom.c").
* Variant names rest on list order in `actors.py`; confirm in game.
* Five Mimic actions sit at the end of dog.c (ROM order); the Mimic section covers them.

### Centipede (Tentacle)

A ground monster: a head plus four trailing body segments that follow its path. Category
`MONSTER_CATEGORY_TENTACLE`. Source: `src/monsters/centipede/` (one unit per function, plus
`tentacle_body.c`), `include/monsters/centipede/centipede_body.h`,
`centipede_segment_animation.h`, `include/monsters/centipede_spread.h`.

#### Layout

`struct TentacleBody` (0x934 bytes) = `struct RoomActor` (0x3D4) + `segments[4]` + the
centipede's own state (`centipede_body.h`). Shared chase code sees it as `struct ChaseActor`.

`struct TentacleAnimationSegment` (0x128 each, at 0x3D4):

| member | what | evidence |
|---|---|---|
| `sprite` | DisplaySequenceSprite; `sprite.position` is the segment's position | CentipedeBody_InitSegmentAnimations (Sprite_Init) |
| `graphics` | SpriteRenderResource | AnimData_Load in CentipedeBody_InitSegmentAnimations |
| `attackCollider`, `bodyCollider` | per-segment colliders | Centipede_InitSegmentColliders |
| `animation` | sequence state, script, direction, `status` | CentipedeBody_RestartSegmentAnimations |
| `wavePhase` | sine index of the sideways wave | Centipede_UpdateSegmentWave |
| `swayAngle` | sine index of the sway, 0x18 apart at creation | Centipede_SwaySegments |
| `targetPosition`, `offset` | trail target, display offset | Centipede_ShiftSegmentTrail, Centipede_SwaySegments |

Segment `status` (`enum TentacleSegmentStatus`): `REMOVED` 1 (collider gone, sprite hidden by
Centipede_HideRemovedSegments), `FOLLOWS_TRAIL` 2, `MARKED` 4 (the separate segment body).

#### Creation (Centipede_Init)

Script keywords read: `M` placement flags, `N` body mode, `l` two health limits (default
0x12C each), `b` status 0x200, `F` find script, `R` script id, `A` health/defense/reward
block, `X` experience, `K` HUD kind (default 2), `V` HUD label, `H` status 0x800, `C` palette
offset, `p` position (also `savedPosition`), `P` release frame (`releaseFrame`, default 300),
`S` start hidden. Palette banks 0x22A / 0x192. Callbacks installed: update
Centipede_OnUpdate, animation query Centipede_OnResolveVariantValue, reaction gate
Centipede_EnterReactionIdle, route reset Centipede_ResetAtSavedPosition, landing
Centipede_ScatterSegmentOffsets, damage recovery Centipede_RecoverFromSegmentLoss, destroy
CentipedeBody_Destroy. Then Centipede_SelectWanderRoute and state (0, 0, 2).

Segments (CentipedeBody_InitSegmentAnimations): `segmentCount` 4, `remainingSegments` 4,
`healthPerSegment` = health / 5.

#### Movement

* Walking speed comes from the animation: Centipede_OnResolveVariantValue returns a step of
  0x1C, 0x1F, 0x26, 0x30 on the first tick of crawl frames 0-3 and sets status 0x10000.
* Every `trailShiftPeriod` frames (1) each trailing segment's target becomes the position of
  the one ahead (Centipede_ShiftSegmentTrail); Centipede_UpdateSegmentPositions closes the gap.
* Wander (Centipede_SelectWanderRoute): picks a neighbor cell not in the 6-entry route history,
  never reversing; `wanderAttempts` grows (+1, +2, +8); past 16 it turns toward the target
  heading. `routeMotionTimer` = 40 per route.
* Facing (CentipedeBody_GetDirectionFrame): eight 32-unit sectors, rows 0-4, 5-7 mirrored.

#### Behavior table (CentipedeBody_InitBehaviorTable, `actionCallbacks`)

| # | handler |
|---|---|
| 0 | CentipedeBody_UpdateSpiral |
| 1 | CentipedeBody_ReturnToCellCenter |
| 2 | CentipedeBody_ApproachWaypoint |
| 3 | SceneActorRoute_UpdateTimedPhase |
| 4 | Centipede_UpdateKnockback |
| 5 | Centipede_UpdateKnockbackSlide |
| 6 | CentipedeBody_UpdateSpreadWander |
| 7 | CentipedeBody_UpdateRetreat |
| 8 | CentipedeBody_UpdatePursuit |
| 9 | SceneActorReaction_UpdateRouteRecovery |
| 10 | SceneActorRoute_UpdateDelayedEntry |
| 11 | SceneActorControl_UpdateContactWait |

#### Attack controls (control kind in parentheses)

| control | kind | does |
|---|---|---|
| CentipedeBody_UpdateSpreadWindup | 38 | rises; at height 200 (300 with more than 3 segments) goes to release; sets attackFlags 0x2 |
| CentipedeBody_UpdateSpreadRelease | 39 | segments fan out; ends after `releaseFrame` frames, clears 0x2 |
| CentipedeBody_UpdateChargeSpread | 35 | after the spread preparation rises past 255 |
| CentipedeBody_BeginDirectedAttack | 36 | directed lunge, sways 18/6 |
| CentipedeBody_UpdateAttackRecovery | 37 | |
| Centipede_UpdateReappear | 13 | after CentipedeBody_UpdateHiddenTransition (frame > 0x1A): shows the body, sound 0xEE, restores the saved snapshot with full health |

During an attack (motion flag 0x100) the head and every segment within 0x100 of the player
use attack slot 1, else slot 0 (Centipede_UpdateHeadAttack, Centipede_UpdateSegmentColliders).

#### Damage

Centipede_RecoverFromSegmentLoss: sound 0x211 (0x19C for the alternate variant), attackFlags
0x4, `hitReactionTimer` 240, `pulseSoundDelay` 16, then removes segments
(Centipede_RemoveLastSegment, never below 2 left) until `remainingSegments` = health /
`healthPerSegment`; behavior 5. While `hitReactionTimer` runs the animation plays at 1/3
speed with sound 984 every 24 frames, 1/2 in the last 59 (Centipede_UpdateRecoveryPace).
Defeat removes every segment with a spark burst (Centipede_RemoveAllSegments).

`attackFlags`: 0x1 marked segment body live (Centipede_ActivateMarkedSegment /
Centipede_ReleaseMarkedSegmentBody), 0x2 spread wind-up (set by CentipedeBody_UpdateSpreadWindup,
cleared by the lunge, a hit or Centipede_ResetAtSavedPosition), 0x4 airborne: set when the lunge
launches (CentipedeBody_BeginDirectedAttack) or a hit knocks it back, cleared on landing by
Centipede_ScatterSegmentOffsets with sound 0x3D4. It is not the hit recovery, which is
`hitReactionTimer`.

#### Measured

`pilot-white-forest-tarot-card` (240 health, 48 per segment) and `bank0029-axe-contact` (224,
44); `probemem` on `Centipede_OnUpdate`. Each hit: behavior 5, `hitReactionTimer` 240, 0x4 for
about 31 frames until the landing; `remainingSegments` 4 -> 3 at 155 health, 2 at 115, and still
2 at 75 and 35 (never below 2). Between hits behaviors 7 (retreat) and 8 (pursuit). The spread:
behavior 6, control 38 with 0x2 for 30 frames, 39; then either phase 2 controls 35 -> 36 (0x2
replaced by 0x4 at launch, 0x4 cleared on landing) -> 37, or 39 held 182 frames and back to the
route.

#### Modder numbers

Segments 4 (InitSegmentAnimations); health per segment health/5; step lengths
{0x1C,0x1F,0x26,0x30}; release frame keyword `P` (300); spread height 200/300; hit timer 240;
pulse period 24, sound 984; recovery sound 0x211/0x19C; reappear sound 0xEE; wander route
time 40; turn-to-target after 16 attempts; collider sizes 64x128x64 (body), 64x100x64 (attack).

#### Unknown

TentacleBody 0x876[2], 0x8D5, 0x8DC[8], 0x8F6[2], 0x90C[0x18]; CentipedeRoute 0..0xB;
segment 0x10B[9]; status bit 0x10000 set by the animation query; `spin` meaning.

### Golem

Source: `src/monsters/golem/` (`golem_main.c` 080C4794-, `golem_2.c` 080C9844-,
`golem_main_2.c` 080CC910-), header `include/monsters/golem/golem.h` (`struct Golem`,
`enum GolemFlag`, `enum GolemBehavior`, `enum GolemAnimation`) and `golem_charge.h` (motion
and animation inlines). `skeleton.c` includes `golem.h` for `Actor_StepTowardTargetAxis`.

#### What it is

A chase actor (`struct ChaseActor` first, own members from 0x624, 0x6B0 bytes in all,
`MONSTER_CATEGORY_GOLEM`) that **rolls** at the player along the room's cell grid and, once
its dash meter is full, **dashes**. A roll only moves in the four cardinal directions: every
roll starts by snapping the route destination onto the Golem's row or column
(`Golem_AlignRollTarget`).

#### Creation

`Golem_Create` allocates `sizeof(struct Golem)` and calls `Golem_Init`. Keywords read
(`MonsterInit_ReadKeywordHalfword`): `M` placement flags, `F` find script, `R` script id,
`K` HUD kind (default 2). `Golem_Init` sets stamina 0xA0, `settleSpeed` 2 and installs
`sGolemBehaviorHandlers` (`Golem_InitSpecialActionHandlers`) and the alert handlers
`Golem_UpdateScriptedAction` / `Golem_ResumeDelayedRoute` (`Golem_InitActionHandlers`).
`RoomActor.paletteOffset` is the variant: variant 0 needs a full 400 meter to dash, the
others 200 (`Golem_CanDash`).

#### Per frame

`Golem_OnUpdate`: `Golem_TickFacingQuadrant` (facing quadrant, `previousHeading`), the state
callback and control dispatch (skipped during hit lock unless motion flag 0x2000), then
`Golem_UpdateEffectsAndContacts`: camera shake countdown, `Golem_TrackTargetDestination`
(follows the target's cell while rolling or chasing, motion flags 0x180, unless dazzled or a
destination is held by `GOLEM_FLAG_DESTINATION_SET`), `Golem_ClearDestinationFlag`,
`Golem_UpdateAttackProperties`.

#### Roll/dash state machine (state 0, phase 2; `enum GolemBehavior`)

| # | Behavior | Control installed | Leaves to |
|---|---|---|---|
| 0 | `Golem_BeginRoll` | `Golem_BeginRollWindup` (0x25), which goes on to `Golem_UpdateRollWindup` (0x22) | stamina 120, align, then 1 |
| 1 | `Golem_Roll` | `Golem_UpdateRolling` (0x23); speed ramps up by 10 a frame | 7 on reaching the cell it rolls to, or when the target is dazzled (`Golem_BeginSlideStop`: slide 0x2B, −30 stamina); 2 after turning more than 31 off the roll line (`Golem_TurnAway`: 0x26, −10; 3 instead if that empties stamina); out of stamina mid-roll: state 3, phase 1 (chase or route) directly |
| 2 | `Golem_DashOrRoll` | entered under `Golem_UpdateTurnStop` (0x26); then the dash windup (0x28) or rolling | 4 if `Golem_CanDash`, else 1 |
| 3 | `Golem_EndRoll` | `Golem_UpdateRollStop` (0x27) | chase/route (state 3, phase 1) |
| 4 | `Golem_WaitDashWindup` | `Golem_UpdateDashWindup` (0x28) | 5 after 120 frames |
| 5 | `Golem_RunDash` | `Golem_UpdateDash` (0x29), speed 0x200 | 3 after 31 frames or when the control ends (a hit ends it); reports `dashHitId` to `targetQuery` |
| 6 | `Golem_WindUpThenRoll` | windup (0x22) | 1 |
| 7 | `Golem_DashOrRecenter` | entered under `Golem_UpdateSlideToStop` (0x2B); costs another 30 stamina | 3 if the target is dazzled, or out of stamina with no dash; 4 if `Golem_CanDash`; 6 when within the cell's center; else roll to the center (1) |
| 8 | `Golem_RecoilThenRoll` | `Golem_UpdateRecoil` (0x2A) | 1 |
| 9 | `Golem_ArriveAndRestore` | arrival | chase route |

So reaching a cell costs 60 stamina in all (30 for the slide, 30 in behavior 7) and a turn 10;
from 120 a Golem rolls two cells, then dashes if its meter allows, else stops (behavior 3).
Stop moves (`Golem_UpdateRollStop`, `Golem_UpdateTurnStop`) run `stopPhase` 0 slow down, 1
center on the cell, 2 wait `settleFrames` (15 frames for the turn stop); the slide
(`Golem_UpdateSlideToStop`) loses 0x10 speed a frame and ends 12 frames after stopping. The
first zero-speed frame after arriving at a cell plays variant event sound 4
(`stopSoundPending`).

**Measured** (`pilot-ancient-tree-ivy-grab` cut at poll 4050, then 4,000 polls standing still;
two Golems, variant 0; `probemem` on `Golem_OnUpdate`): roll 120 → turn 110 (behavior 2,
control 0x26) → roll → cell reached (behavior 7 under 0x2B: 80, then 50) → windup (6) → roll →
cell reached (20, then −10) with the meter at 400 → dash windup (4) for 121 frames → dash (5,
0x29, speed 0x200) ended after 17 frames by contact with the player (meter +200, `dashHitId`
set) → behavior 3 (0x27) → chase. `GOLEM_FLAG_HIT` was set by each hit and cleared by the next
roll windup, which then lasted 3 frames instead of 69.

#### Dash meter

`Golem_FillDashMeter` (behaviors 2 and 7: after each turn and each cell reached): while the target (the partner
slot in co-op, `gEngineFlags & 0x4800`, else player 0) is not dazzled (status 0x20000) and
motion flag 0x80 is set, add `(0x400000 - distance) >> 16`, capped at 400. Contacts
(`Golem_OnAttackCollision`): head-on, during a dash (control 0x29) or when not rolling add 200
(`Golem_AddDashImpact`) and remember the hit player's collision id; a side contact mid-roll
by an undazzled player sets the meter to 400.

#### Hits and defeat

`Golem_UpdateHitReaction` (golem_2.c): counts `responseCount` to 3, sets `GOLEM_FLAG_HIT` (the
next roll windup skips its random 30-80 frame wait, `Golem_UpdateRollWindup`), stamina 120,
camera shake 30 for 20 frames. `Golem_UpdateDefeat`, `Golem_UpdateDying` (animation 6,
collapse), `Golem_UpdateDeath` / `Golem_UpdateRevival*` (animation 7, reform).

#### Numbers a modder would change

| What | Value | Where |
|---|---|---|
| Starting / per-roll stamina | 0xA0 / 0x78 | `Golem_Init`, `Golem_BeginRoll`, `Golem_UpdateHitReaction` |
| Turn / cell-reached stamina cost | 10 / 30 + 30 | `Golem_TurnAway` and `Golem_BeginSlideStop` (inlines in `Golem_Roll`), `Golem_DashOrRecenter` |
| Dash threshold | 400 (variant 0), 200 | `Golem_CanDash` |
| Meter cap, contact gain | 400, +200 | `Golem_FillDashMeter`, `Golem_AddDashImpact` |
| Dash speed, length | 0x200, 31 frames | `Golem_RunDash` |
| Dash windup | 120 frames | `Golem_WaitDashWindup` |
| Roll windup | random 30-80, 0 after a hit | `Golem_UpdateRollWindup` |
| Slam shake | strength 30, 20 frames | `Golem_UpdateDash`, `Golem_UpdateHitReaction` |
| Terrain acceleration | per-variant max/accel table | `Golem_AccelerateForTerrain` |

#### Unknowns

`countdown` (0x626) is decremented but never set by Golem code; `initialRange` (0x62C) and
`pursuitFrames` (0x686) are written only; `field67C`, `field693`, `unknown692` and the
`unknown630/636/664/674/6A4` gaps are never touched by Golem code. Phase 0 behavior 7 (set by
`Golem_ResumeBehaviorAfterDisplacement`) and state 3 phase 1 are the shared chase machine's,
not `enum GolemBehavior`.

### Ivy

The Ivy is a vine that grows out of one terrain cell. It rises when something stands next to it,
grabs that player or monster, holds and squeezes it, then lets go and sinks back. It is a
ChaseActor registry monster: `struct Ivy` (`include/monsters/ivy/ivy.h`, 0x640 bytes) embeds
`struct ChaseActor chase` and adds the hold state. The code is the first part of
`src/monsters/ivy/ivy.c`, from `Ivy_UpdateActiveState` (080ED3A0) to `Ivy_Create` (080F0C20 area).

**Note:** `ivy.c` ends at `Ivy_Create`. The Sword task code that followed it in ROM
(080F1C08..080F4B94: the old tail of `ivy.c`, `child_group.c`, `ivy_child.c` and the
`PhaseObject_*` / `ColorPulse_*` files) now lives in `src/monsters/sword/`. See the Sword section.

#### Creation and script keywords

`Ivy_Create` allocates `sizeof(struct Ivy)` and calls `Ivy_Init`, which sets category
`MONSTER_CATEGORY_IVY` and reads the shared monster keywords (`IvyInit_InitializeBody`: M, N, l,
b, F, R, A, X, K, V, H, L), then these Ivy keywords:

| Keyword | Read by | Meaning |
|---|---|---|
| `P` half | `Ivy_Init` | `unusedTargetMissLimit` (300 in the Ancient Tree); nothing in Ivy reads it (the Octopus reads this slot as `targetMissLimit`) |
| `P` byte | `Ivy_Init` | `interval`: frames between squeezes of a held player (`Ivy_UpdateHold`) |
| `P` byte | `Ivy_Init` | `escapePresses`: d-pad presses that free a held player |
| `d` | `Ivy_Init` | `retreatScript`, run on the first knockdown (`Ivy_UpdateDefeat`) |
| `E` | `Ivy_Init` | status flag 0x2000000 |
| `S` | `Ivy_Init` | start hidden (`SceneActorPlacement_HideActor`) |

`Ivy_Init` moves the body half a cell (+0x20 x and z) so it stands in the middle of its cell.
With world flag 0x400 the Ivy starts in its rise control (`Ivy_Rise`).

#### Parts

One body. `Ivy_InitializeContactColliders` sets collider A (body, contact `Ivy_OnPrimaryContact`,
flags 0x5005) and an attack collider of size zero. The drawable is a
`SceneActorAnimationSequenceDrawable` (drawableKind 0, 0x5C bytes); its `sprite.priority` moves
between 1 (holding a player, in front), 2 (risen) and 3 (sunk). No children.

#### State machine

The ChaseActor runs state → phase → table entry (`include/monsters/scene_actor_chase_step.h`).
`Ivy_InitControlPresets` installs the tables.

Actions (phase 0, `sIvyActionHandlers`, `enum IvyAction`):

| # | Handler | Does |
|---|---|---|
| 0 WAIT_FOR_TARGET | `Ivy_WaitForAdjacentTarget` | after 30 frames with a target in an adjacent cell (`Ivy_FindAdjacentTarget`), state CONTROL_ONLY, control `Ivy_UpdateGrabAttack` |
| 1 RISE | `Ivy_RiseFromHiding` | control `Ivy_Rise`, then `Ivy_UpdateActiveState` |
| 2 COOL_DOWN | `Ivy_WaitThenResetPhase` | wait 30 frames, reset the phase (`Ivy_ResetPhase`) |
| 3 WITHER | `Ivy_UpdateWithering` | control `Ivy_Wither` |

Behaviors (phase 2, `sIvyBehaviorHandlers`, `enum IvyBehavior`):

| # | Handler | Does |
|---|---|---|
| 0 GRAB | `Ivy_WaitForHold` | control done: control `Ivy_UpdateHold`, behavior HOLD. Nothing in the tree selects phase 2 behavior 0: a landed grab (`Ivy_UpdateGrabAttack`) installs the hold and behavior HOLD itself |
| 1 HOLD | `Ivy_WaitThenBeginRelease` | control done: `Ivy_BeginRelease`, behavior RELEASE |
| 2 RELEASE | `Ivy_WaitThenResumeActive` | control done: active again, action COOL_DOWN |
| 3 RELEASED | `Ivy_StayReleased` | nothing |

Withdrawn table (`sIvyWithdrawnHandlers`): `Ivy_WaitLimitThenResetPhase`,
`SceneActorControl_CountFlaggedFrames`, `Ivy_HideAfterDefeat`.

Controls (`enum IvyControlKind`, the kind passed to `SceneActorChase_SetControl`): GRAB 3
`Ivy_UpdateGrabAttack`, ACTIVE 0x22 `Ivy_UpdateActiveState`, HOLD 0x25 `Ivy_UpdateHold`,
RETRACT 0x27 `Ivy_RetractAfterGrab`, RELEASE 0x29 `Ivy_BeginRelease`, RISE 0x2A `Ivy_Rise`,
HIT_RECOIL 0x2B `Ivy_UpdateHitRecoil`, WITHER 0x2E `Ivy_Wither`.
Animation slots are `enum IvyAnimationSlot` (STAND 0, HIT 3, GRAB 5, DEFEAT 10, ACTIVE 0xE,
RISE 15, WITHER 0x10, RETRACT 17, HOLD 0x12, SINK 20, RELEASE 0x15).

#### The hold (`Ivy_UpdateHold`)

* The held thing is placed every frame at `sIvyGrabOffsets[flip][frame]` from the Ivy.
* A held **monster** (body mode 4) is drained after 140 frames: its health goes to 0 and it
  runs its group's defeat-burst control.
* A held **player** (mode ≤ 3) is hit every `interval` frames with `attacks.power[1]` /
  `attacks.attributes[1]`. The player breaks free when down or after more than `escapePresses`
  d-pad presses since the grab (`Ivy_PressesSinceGrab`, counting the player's
  `facingChangeEffects`, which `LinkPlayer_AdvanceActionTick` increments on each d-pad press).
* The control ends after 180 frames either way; behavior HOLD then runs the release
  (`Ivy_BeginRelease`, behavior RELEASE) and COOL_DOWN. A player who breaks free skips the
  release: `Ivy_UpdateHold` puts them on the cell's center and goes straight to action
  COOL_DOWN (phase 0) under the ACTIVE control.

**Measured** (`pilot-ancient-tree-ivy-grab`, three Ivies, `probemem` on `Ivy_Update`): `P` gave
`interval` 10 and `escapePresses` 6. The player stepped next to one: 30 frames later state 3
under GRAB (3); the grab landed 37 frames on (state 0, phase 2, HOLD under 0x25,
`captureFlags` 2, `startPresses` = the press counter, 18). The player lost 3 life every 10
frames and mashed the d-pad; at 7 presses past the start the Ivy let go (32 frames of hold):
phase 0 action COOL_DOWN under 0x22, `captureFlags` 0, and 32 frames later action
WAIT_FOR_TARGET. The hold limit, the drain of a held monster, the rise and the defeat were not
reached.
* `captureFlags` (`enum IvyCaptureFlag`): HOLDS_PLAYER while a player is held, RELEASED after.

#### Damage and defeat

`Ivy_OnDamage` → `Ivy_UpdateHitRecoil` (animation HIT). `Ivy_UpdateDefeat`: unless
`hitReactionFlags` has `IVY_HIT_FINAL_DEFEAT` (0x10), the Ivy runs `retreatScript` once and
revives (`Ivy_Revive`) with its default health after 20 frames. With the flag it plays the
defeat burst, drop and defeat scripts, unlocks the bestiary entry and gives experience.

#### Sounds

475 rise (`Ivy_Rise`), 0x1DD grab, 0x1DE hold, 0xE5/0xE6 release and final defeat,
0x211/0x13E hit.

#### Modder numbers

All in `src/monsters/ivy/ivy.c`: 30-frame waits (`Ivy_WaitForAdjacentTarget`,
`Ivy_WaitThenResetPhase`), drain after 140 and hold limit 180 (`Ivy_UpdateHold`), revive
delay 20 (`Ivy_UpdateDefeat`), body collider size and the +0x80 offset
(`Ivy_InitializeContactColliders`), grab offsets `sIvyGrabOffsets`. Per placement: `P` and `d`.

#### Unknowns

* `unusedTargetMissLimit` (`P` first value): written, never read.
* `Ivy_Sink` and `Ivy_UpdateInactiveState` have no caller or table entry in the tree.
* `unknown624[8]`, `unknown630[4]`, `unknown63F` in `struct Ivy`.
* `Ivy_FindNearestPlayer` reads `gPlayers[0]` through its address; written as `gPlayers[0]`
  the literal pool differs.

### Lun (Klorofolun, Burrnun, Chillun)

Source: `src/monsters/lun.c` (0809AE0C-0809ECF0, one unit), header `include/monsters/lun.h`
(`struct Lun`, `enum LunVariant`, `LunFlag`, `LunAction`, `LunAlert`, `LunBehavior`,
`LunAnimationSlot`, `LunControlKind`, the hover `#define`s).

#### What it is

The floating "-lun" spirits (`MONSTER_CATEGORY_LUN`, 0x11): a chase actor (`struct ChaseActor`
base, own members from 0x3D4, 0x44C bytes). `RoomActor.paletteOffset` is the variant
(`enum LunVariant`): 0 Klorofolun, 1 Burrnun, 2 Chillun. `Bestiary_GetEntryForActor` case 17
maps them to Monster Book entries 68-70 (names 9906-9908, descriptions 2577-2579: blood
drain, fire, freeze). A Lun drifts above its route, and when it reaches the player it
**latches onto their head**: a Klorofolun slows the player and drains them; a Burrnun or
Chillun burns or freezes them. The player shakes it off by turning around.

#### Creation

`Lun_Create` allocates `sizeof(struct Lun)` and calls `Lun_Init`. Keywords: the shared
MonsterInit set (`M` placement, `N` body mode, `l` attachment limit/restart, `b`, `F` find
script, `R` script id, `A` health/defense block, `X` experience, `K` HUD kind, `V` HUD label,
`H`, `S` start hidden), then Lun's own:

| keyword | read by | meaning |
|---|---|---|
| `C` | `Lun_ReadPalette` | variant (palette offset from base bank 0x8C, alternate 0x192) |
| `r` | `Lun_ReadRoute` | route id and start point; the wander points are its points |
| `p` | `Lun_ReadPosition` | explicit position (x, y, z) |
| `P` | `Lun_Init` | byte 0 `drainPeriod` (frames per drain/build-up step), byte 1 `shakeOffTurns` |
| `l` | `Lun_Init` | first value: `chaseDuration`, frames a chase lasts after the last sighting |

Sprite resource 0xD28E (`MonsterInit_InitializeSprite`). Colliders (`Lun_InitColliders`): body
0x10x0x80x0x10 (hits, `Lun_OnBodyContact`), latch collider `colliderB` 0x10x0x54x0x10, flags
0x2003, callback `Lun_TryLatchOnPlayer`. Script command 6 is `Lun_ScriptThrowOff`.

#### Per frame

`Lun_OnUpdate`: `Lun_UpdateHoverAndChase` (`Lun_UpdateHoverHeight`, `Lun_UpdateChaseTimer`),
the state callback, control dispatch, `Lun_UpdateTerrainBounce`. The hover holds
`LUN_HOVER_HEIGHT` (0x104) above the ground, or `LUN_HOVER_HEIGHT_LOW` (0x3C) while
`Lun_IsPlayerLow` or player action mode 4, rising along a sine and correcting by 2 per frame
when more than 0x10 off, plus a sprite bob of 32 units. Hover is off while grounded
(`LUN_FLAG_GROUNDED`), latched or thrown (control kinds 0x23/0x24).

#### State 0: actions (phase 0, `sLunActionHandlers`)

| action | function | does | next |
|---|---|---|---|
| 0 WAIT | `Lun_WaitThenWander` | rests; waits for heightOffset >= 240 (`LUN_WANDER_HEIGHT`) and 60 frames | random route point, TURN |
| 1 TURN | `Lun_TurnToDestination` | turn control (one octant per 4 frames), carried drift halves every 4 frames | CHASE if motion flag 0x100, else WANDER |
| 2 WANDER | `Lun_Wander` | curve to the route point, sway ±320 step 12 | at the end: next random point, TURN |
| 3 THROWN | `Lun_UpdateThrownOff` | releases the player, random fling (speed 12, up 10) | on landing (status 0x10): RECOVER |
| 4 RECOVER | `Lun_UpdateRecovery` | lies on the ground, hittable, blinks every 8 then 3 frames (after 40) | after 60 frames: WAIT |

Curves (`Lun_StepCurve`): `curveTime` 0-1024 in steps of 128 along
`MovementCurve_InterpolatePosition`; speed from `sLunCurveSpeeds` {2,3,4,6,8,9,10,12} by
`curveTime / 128` (`Lun_GetCurveSpeed`).

#### Alert (phase 1, `sLunAlertHandlers`) and behaviors (phase 2, `sLunBehaviorHandlers`)

| entry | function | does |
|---|---|---|
| alert 0 FOUND | `Lun_AlertStartChase` | alert pose (60 frames, blink 30), chase flag 0x100, `chaseTimer = chaseDuration`, curve to the player |
| alert 1 LOST | `Lun_AlertWanderAway` | after 60 frames, curve to a random route point |
| behavior 0 LATCHED | `Lun_RideOnPlayer` | moves with the player under `Lun_UpdateLatched`; when it ends, THROWN |
| behavior 1 CHASE | `Lun_ChasePlayer` | curves toward where the player was, renewed at each arrival |

Sighting: `Lun_CheckPlayerInReach` (in sight, within 0x200 vertically, under the sight limit),
then `Lun_StartOrRenewChase` renews `chaseTimer` or raises alert 0. `Lun_UpdateChaseTimer`
gives up when it reaches 0.

#### The latch

`Lun_TryLatchOnPlayer` (player contact on `colliderB`, `contactFlags == 1`): latches when
|hover height − (Lun y − player y)| <= `LUN_LATCH_REACH` (0x20). Klorofolun:
`Player_IncrementActionSpeedBonus(player, 0)` (raises `movementSpeedReduction`) and sound
0x2AD; Burrnun/Chillun: `Player_QueueStatusEffect` 1 (burn) / 2 (freeze) at once.
`Lun_UpdateLatched`, every `drainPeriod` frames: Klorofolun hits with attack record 0
(`PlayerContact_ApplySyntheticContact`); the others add attack record 0's first value to
`effectBuildup` and re-apply the effect past 100. Each player facing change counts; past
`shakeOffTurns` it is thrown off. `Lun_ReleasePlayer` undoes the Klorofolun slow.

All the Lun's timers count its own updates (`RoomActor.frameCounter`, `stateTimer`), not
screen frames: in the busy White Forest rooms the game updates at 30 Hz, so a 10-update
`drainPeriod` is a third of a second.

**Measured** (`bank0029-axe-contact`, four Luns with `P` = 10, 10 and `chaseDuration` 600;
`probemem` on `Lun_OnUpdate`): a Lun sighted the player, ran alert FOUND for 60 updates
(`chaseTimer` set to 600 and counting down), turned, chased (phase 2 behavior 1; `chaseTimer`
renewed to 600 at each sighting) and latched: phase 2 behavior LATCHED under control 0x23,
`LUN_FLAG_LATCHED` set, `effectBuildup` +3 (its attack record's power) every 10 updates (a
Burrnun or Chillun; it never reached 100). The player turned; when `shakeCount` reached 11 (past
`shakeOffTurns` 10) it was thrown (action THROWN, control 0x24, 29 updates in the air), lay in
RECOVER with `LUN_FLAG_GROUNDED` for 61 updates, rose to WAIT and sighted the player again.
Not reached: a Klorofolun's drain, the effect at 100, hits and defeat.

#### Hits and defeat

`Lun_OnHit`: sound 0x211 (0x13E with `reactionSoundVariant`), then `Lun_UpdateHitKnockback`
in state 3. After the knockback: strong hit (motion flag 8) → `Lun_RecoverFromHit` (30
frames); chasing → chase again; otherwise alert 1. `Lun_UpdateDefeat`: animation slot 10,
drop and defeat scripts, Monster Book unlock.

#### Numbers a modder would change

Hover heights and latch reach (`lun.h` defines); wander start height 240 and the 60-frame
waits (`Lun_WaitThenWander`, `Lun_AlertWanderAway`); sway ±320/12 (`Lun_UpdateSway`); curve
speeds (`sLunCurveSpeeds`); fling speed 12 / lift 10 (`Lun_UpdateThrownOff`); recovery
blink 40/60 (`Lun_UpdateRecovery`); effect threshold 100 (`Lun_UpdateLatched`); per room:
`P` and `l` keywords.

#### Unknowns

What `Lun_IsPlayerLow` (passage state with interaction mode 5) and action mode 4 are on screen;
`unknown3DE`, `unknown3FC` (0x18), `unknown440`, `unknown446`; `spawnGroundHeight` is
written but never read; status bit 0x100000 (read here as "hovering") and motion flag 8
("strong hit") are shared RoomActor bits not confirmed elsewhere. Hits, defeat and the hover bits were not measured.

### Slime (`src/monsters/slime.c`, `include/monsters/slime.h`)

**What it is.** A registry monster: `struct Slime` is a `struct RoomActor` (0x3D4) plus 0x38
bytes of its own (0x40C, `Slime_Create`). Category 0x16 (`MONSTER_CATEGORY_SLIME`), GCL command
`C3BC` スライム. It wanders cell to cell, jiggles, and once weakened chases the player and
charges a leap. With a split script it divides into smaller Slimes when hit. Its `update` is
`Slime_Update` (targets player 1, then the shared `SceneActor_UpdateActiveCallbacks`); its class
step is `Slime_OnUpdate`.

**Creation (`Slime_Init`) and script keywords.**

| Keyword | Effect |
|---|---|
| `p x y z` | position; also `previousGround` |
| `j x y z` | a split piece: launch velocity (`secondaryMotion`), flags `SPLIT`+`LANDING_SOUND`, `bounceTenths` 1; starts wandering in state 0 action 2 |
| `m n` (with `j`) | starting health of the piece |
| `n v` | attack collider `responseValue` |
| `f h` | `heightOffset` (drops in); sets `LANDING_SOUND` |
| `s script param` | split script (`Slime_ReadSplitScript`) |
| `C` | color, through `Slime_ReadPalette` → `paletteOffset` (`enum SlimeColor`: 0 yellow, 1 green, 2 purple, 3 gray, 4 red, 5 blue; palette bank 0xCC + color, colors read from those banks in the emulator; the Monster Book has entries for 1, 2, 4 and 5 only) |
| `S` | spawn hidden |

`halfHealth` = starting health / 2; `launchThreshold` = 600 (`SLIME_LAUNCH_THRESHOLD`).
Colliders (`Slime_InitColliders`): body 0x40×0x80×0x40 at y+0x80 (`Slime_ResolveBodyContact`),
attack 0x40×0x64×0x40 at y+0x80 (`Slime_ApplyBodyHit`).

**"Weakened"** means `health < halfHealth` or `SLIME_FLAG_SPLIT` (`Slime_CheckTargetInReach`,
`Slime_UpdateKnockback`, `Slime_OnHit`).

**Actions** (state 0 phase 0, `sSlimeActionHandlers`; the rest are the shared route steps):

| Behavior | Function | Does |
|---|---|---|
| 0 `STAND` | `Slime_Stand` | runs `onStanding` (`Slime_Jiggle`) and the reach check |
| 2 `WANDER` | `Slime_Wander` | walks to `wanderTarget`, new cell on arrival (`Slime_SelectWanderTarget`, two cells ahead) |
| 15 `WAIT_WHILE_NEAR` | `Slime_WaitWhileTargetNear` | waits while the reach check holds; then `Slime_EndWait` |

Alert handler 0 is `Slime_AlertRunFindScript` (face the target, find script, `FOUND_TARGET`).

**Reach check** (`contactQuery` = `Slime_CheckTargetInReach`): the target is tracked, within
0x200 height and within the tracking limit. Weakened: request `CHASE` (0x80), run fast (duration
scale 0x20), `launchCharge` +1. Healthy: request `WAIT` (0x100), consumed by
`Slime_ConsumeWaitRequest` → `Slime_OnInterrupt` → the wait.

**Controls** (`enum SlimeControlKind`):

| Kind | Function | Next |
|---|---|---|
| 0 | `Slime_Jiggle` | random shake request: 8/256 small (0x10), 6/256 big (0x20) per frame |
| 0x26 → 0x22 → 0x23 → 0x24 | `Slime_BeginWait`, `Slime_PlayWaitAtRandomSpeed`, `Slime_PlayWaitAnimation`, `Slime_HoldWait` (64–127 frames) | loops 0x22…0x24 |
| 0x27 | `Slime_EndWait` | state 0, action 0 |
| 0x12 | `Slime_UpdateKnockback` (`onReaction`) | weakened → wander, else stand |
| 0x2A | `Slime_ShakeBeforeLeap` | resets `launchCharge`; after 30 frames → 0x2B |
| 0x2B | `Slime_UpdateLeap` | speed 0x12 along heading, up 0x28, sound 0x3C1; on landing two blob bursts, sound 0x3C2 → 0x2C |
| 0x2C | `Slime_LandFromLeap` | back to wandering |
| 0x29 | `Slime_PlayIdleLoop` | 24/32 jiggle, else again; only reached from the unreferenced `Slime_EndIdleLoop` |

**The leap.** `reactionGate` = `Slime_FollowPlayer`: while chasing, `wanderTarget` is the player;
at `launchCharge >= launchThreshold` it enters 0x2A in state 3. Charge: +1 per in-reach frame
while weakened, +80 per hit (`Slime_OnHit`).

**Hits** (`Slime_OnHit`, the `onContact` after `SceneActorReaction_ResolveDamage`): sound 0x211
(0x3BF for a sound variant), a gray Slime throws a blob burst at the target
(`Slime_EmitTargetedReactionBurst`), +80 charge. With a split script and a hit whose bits miss
`colliderA.statRewardFlags & 0x7F`: split always when weakened, else 25/256. `Slime_Split` calls
the script with 10 values (x, y, z, health, push x, 24, push z, color, parameter, starting health),
throws three blobs (`Slime_EmitDeathDebris`) and marks itself `SPLIT`. Hit flag 0x40000 → knockback.

**Gray Slime** (color 3). Its attack contact (`Slime_ApplyBodyHit`) and blobs carry
`Slime_RollGrayHitFlags`: 0x400008 (180/256) or 0x200004.

**Crush.** `Slime_TakeCrushHit` arms a hit for all health from player 1: a puzzle block that
cannot push it to a same-height cell (`Slime_ResolveBodyContact`, collider flag 0x800), or ground
that rises 2+ steps under a terrain override (`Slime_CheckRisingGround`).

**Defeat.** `Slime_RunDefeatScript` (`onDefeat`): profile entry 10, blobs, blink 30 frames, then
the defeat script (x, y, z, three script arguments, hit owners, body id), the Monster Book entry
for (category, color), the drop script; withdrawn.

**Measured** (`pilot-pirate-island-coffin`, save 0047; `probemem` on `Slime_Update`): healthy
Slimes near the player ran the wait loop (action 15; controls 0x26 → 0x22 → 0x23 → 0x24, hold
64-127 updates) with the WAIT request (0x100) set. `halfHealth` was 66 (health 133),
`launchThreshold` 600. A hit took one from 133 to 5 and split it (+80 charge); the piece started
with health 5 and flags `SPLIT` | `LANDING_SOUND` in WANDER. Defeat: state 1 behavior 2. With
its health poked to 30 while waiting, a Slime stayed in action 15 (the reach check still holds)
with the CHASE request (0x80) set and `launchCharge` +1 per update; at 599 → 600 it entered
state 3 under 0x2A (charge reset), 0x2B after 31 updates, 0x2C after 40 more, then WANDER after
27. The Slime on screen there is red and has color 4 (`Bestiary_GetEntryForActor` gives RED
SLIME for 4); the six palette banks at 0xCC are yellow, green, purple, gray, red, blue.

**Modder numbers** live in `Slime_Init` (600 threshold, collider sizes), `Slime_OnHit` (80, 25/256),
`Slime_CheckTargetInReach` (0x200 reach height), `Slime_ShakeBeforeLeap` (30 frames),
`Slime_UpdateLeap` (0x12, 0x28), `Slime_HoldWait` (64–127), `sSlimeMovePulses` (walk pulse per frame).

**Unknowns.** `unknown3DC`, `unknown3F4` (never touched in slime.c); what the gray Slime's hit-flag bits do
to the player; withdrawn behavior 2 after defeat; the animation profile entry numbers (1, 3, 10,
14–18) have no names; `SLIME_FLAG_FOUND_TARGET` is never read.

### Ghost

A floating monster (actor CCD3, `MONSTER_CATEGORY_GHOST`, `src/monsters/ghost.c`,
`include/monsters/ghost.h`). It drifts between the points of its route, notices the player
moving, swoops at them, grabs them and drains energy while slowing them down. Sunlight (or a
world flag) makes it fade out; it trails four afterimages while swooping. A RoomActor class
(heap block from `Ghost_Create`, no Task header); its own members start at 0x3D4, size 0x62C.

#### Creation and script keywords (`Ghost_Init`)

| Key | Effect |
|---|---|
| `r` | route (`GhostRouteCursor route`); points read by `Ghost_PickRandomRoutePoint` |
| `p` | placement; `baseHeight` = ground height there |
| `l` | `giveUpDelay`: frames a pursuit lasts (`Ghost_TickGiveUpPursuit`) |
| `P` | `drainInterval`, `drainDuration`, `particleStyle` (`Ghost_UpdateDrainControl`) |
| `g` | `GHOST_FLAG_WORLD_FLAG_LIGHT`: world flag 0x20 reveals/vanishes it instead of the sun |
| `i` | `GHOST_FLAG_ALWAYS_HIDDEN`: stays invisible while scripted |
| `d` | `talkScript` + squared trigger range; installs the scripted table (`Ghost_InstallScriptedTable`) |
| U S C A X K V H M N F R b | shared monster keywords (`MonsterInit_*`) |

Script commands: entry 6 `Ghost_CommandReleasePlayer`, entry 7 `Ghost_RequestVisibility`.

#### State machine

`base.state` 0 (active) picks a table by `base.phase`; `base.behavior` indexes it.

| Phase | Table (installer) | behavior → handler |
|---|---|---|
| 0 | actionCallbacks (`Ghost_InstallActionTable`) | 0 IDLE `Ghost_IdleThenWander` (hover 60 frames, pick a route point) · 1 TURN `Ghost_TurnToDestination` · 2 FLY `Ghost_FlyToDestination` (swaying curve) · 3 RECOIL `Ghost_Recoil` · 4 SWOOP `Ghost_Swoop` (nine-point curve onto the player) |
| 1 | alertCallbacks (`Ghost_InstallAlertTable`) | 0 `Ghost_ApproachPlayer` · 1 `Ghost_WanderAfterLosingTarget` |
| 2 | behaviorCallbacks (`Ghost_InstallBehaviorTable`) | 0 DRAIN `Ghost_DrainPlayer` · 1 CIRCLE `Ghost_CirclePlayer` · 2 CHASE `Ghost_ChasePlayer` |
| state 2 | scriptedCallbacks (`Ghost_InstallScriptedTable`, keyword `d` only) | `Ghost_UpdateFacingTrigger` then shared trigger controls |

Flow: idle → wander (TURN, FLY). When `Ghost_ReactToPlayerMovement` first sees the player move
within reach it sets `GHOST_FLAG_PURSUING` and enters phase 2 CIRCLE (it loops around the
player, each loop slower). While pursuing, each later move of the player starts a SWOOP (phase
0 action 4, a nine-point curve onto the player), and a swoop that ends without contact goes
back to CIRCLE. Body contact (`Ghost_OnBodyContact`, `Ghost_GrabPlayerOnContact`) enters phase
2 DRAIN with control `GHOST_CONTROL_DRAIN` (0x23): the player's `movementSpeedReduction` rises
by `GHOST_SLOWDOWN` (3) and `Ghost_HoverAbovePlayer` holds it `GHOST_HOVER_HEIGHT` (220; 100
while crouching) above the player without bobbing; energy is drained every `drainInterval`
updates. The drain ends when the player has changed facing more than `drainDuration` times
(`facingChangeEffects`, counted from the grab in `drainElapsed`) or when the player's energy
is 0 → RECOIL with control `GHOST_CONTROL_RECOIL` (0x24), `Ghost_EndPlayerSlowdown`. A hit
(`Ghost_UpdateHitStagger`, sound 0x12A) enters CHASE. `Ghost_TickGiveUpPursuit` drops the
pursuit after `giveUpDelay` updates without a swoop (each swoop renews it) and flies to a
random route point (`Ghost_EndPursuit`, `Ghost_ReleasePlayer`).

**Measured** (`bank0029-axe-contact`, two Ghosts in White Forest, `P` = 3, 10, `l` = 300;
`probemem` on `Ghost_OnActorUpdate`; the run cut at poll 12,700 and continued with a turn left
or right every 153 frames): each Ghost faded in (`GHOST_FLAG_APPEARING`, `visibilityTimer` to
31), flew its route, then on the player's first move went to CIRCLE with `PURSUING` set and
`giveUpTimer` 300; every later move started a SWOOP, and each swoop ended in CIRCLE. One swoop
touched the player: DRAIN under 0x23 with `GHOST_FLAG_SLOWING_PLAYER`; `drainElapsed` went up
by one at each of the player's turns (1, 2, 3, 4, 153 frames apart, exactly the input), and the
drain ended at the player's energy reaching 0, not at `drainDuration` (10): RECOIL (control
0x24), the slowdown flag cleared, then TURN, FLY. Not reached: a hit, the CHASE behavior,
giving up, sunlight, the scripted table.

#### Visibility (`Ghost_UpdateVisibility`, `Ghost_TickVisibilityTransition`)

Sun level > 0 (or world flag 0x20 with `g`) sets `GHOST_FLAG_VANISHING`; otherwise
`GHOST_FLAG_APPEARING`. Each fade flickers over `visibilityTimer` frames (sound 0x21E).
`Ghost_TickTouchReveal` keeps it drawn `touchRevealFrames` after touching the player.

#### Modder numbers

| Value | Where |
|---|---|
| flying speed 4 | `Ghost_GetMoveSpeed` (animationQuery) |
| slowdown 3 | `GHOST_SLOWDOWN`, `Ghost_GrabPlayerOnContact` / `Ghost_EndPlayerSlowdown` |
| hover 220 / 100 | `Ghost_HoverAbovePlayer` |
| sway ±0x140 | `GHOST_SWAY_LIMIT`, `Ghost_UpdateCurveSway` |
| idle 60 frames | `Ghost_IdleThenWander` |
| curve step 128 of 1024 | `curveTime`, `Ghost_AdvanceMovementCurve` |
| palettes 0x1EB / 0x192, timer 0x1EE | `Ghost_SetAfterimagePaletteWord`, `Ghost_Init` |
| resource 0xD637, sequence 0x29FB | `Ghost_Init` |
| sounds 0x3CB grab, 0x3CC drain end, 0x21E fade, 0x12A stagger | as named |

#### Unknowns

* `GHOST_FLAG_SWOOP_AWAY` (0x4) has no setter in this file; flag 0x1 is cleared by
  `Ghost_ReleasePlayer` but never read here.
* `approachDistance` is written by `Ghost_Swoop` and never read.
* `unknown5B1`, `unknown5BF`, `unknown5C2`, `unknown5DC`, `unknown620`, `unknown626`.
* The variant-1 Ghost's status timer (`Player_StartStatusTimer(player, 1, 900)` while draining)
  was not seen.

### Octopus

`src/monsters/octopus.c`, `include/monsters/octopus.h`. Category `MONSTER_CATEGORY_OCTOPUS`, a
`struct ChaseActor` with 0x18 bytes of its own (`struct Octopus`, 0x63C; `Octopus_Create`).

**In the game:** it sits in one terrain cell. Someone who steps onto the cell next to it makes it
rise (`Octopus_WaitHiddenForTarget`) and, 30 updates later, grab. With no one next to it for 60
updates it watches instead (behavior 5) and shoots at a player in range
(`Octopus_WatchForNearbyPlayer` → `Octopus_ShootAtTarget`); after the shot it rises
(`Octopus_EmergeThenGrab`) and grabs anyone on the cell in front. The grab
(`Octopus_UpdateGrabAttack`) runs in state 3 (`SCENE_ACTOR_STATE_CONTROL_ONLY`); a grab that
connects goes straight to the hold (`Octopus_UpdateHold`), which squeezes the target every
`interval` updates. Changing facing more than `escapePresses` times frees a player, as with the
Ivy. Otherwise, after 180 updates it lifts the target over its head
(`Octopus_ThrowCapturedTarget`), slams it twice (`Octopus_SlamCapturedTarget`) and sinks. The
code is the Ivy's with other animations and the extra throw and slam.

**Creation:** `Octopus_Init` reads the script keywords below. It also sets palette 0x248/0x192,
sprite 0xD291/0xDCEB (widget 0xCB05) and colliders (`Octopus_InitColliders`: body 64×256×64,
flags 0x5005; the attack collider is always disabled by `Octopus_DisableAttackCollider`). The
body is moved from the cell's corner to its center (+0x20 on x and z). It starts sunk
(`Octopus_BeginIdleAnimation`).

| keyword | what |
|---|---|
| `M` | placement flags |
| `N` | body mode |
| `l` | three words: two health limits, the withdrawn wait (gate duration) |
| `A` / `X` | health and stats / experience |
| `K`, `V` | HUD kind and label |
| `b`, `H`, `L`, `E` | status flags 0x200, 0x800, 0x8000, 0x2000000 |
| `F`, `R` | find script, script id |
| `S` | start hidden |
| `P` | halfword `targetMissLimit`, byte `interval`, byte `escapePresses` |

Script command 9 is `Octopus_BeginReturnToRoutePoint`. After 60 frames it runs
`Octopus_ReturnToRoutePoint`, which sinks to the home point, dims the palette by 3 banks and
turns off terrain collision.

**State 0, phase 0 (`enum OctopusAction`, `sOctopusActionHandlers`):**

| # | handler | does |
|---|---|---|
| 0 | `Octopus_SinkThenRest` | submerge, then rest 30 frames under the delay control |
| 1 | `Octopus_WaitHiddenForTarget` | someone adjacent: emerge → action 2; 60 frames: behavior 5 |
| 2 | `Octopus_WaitForAdjacentTarget` | target adjacent for 30 frames: face it and grab; more than `targetMissLimit` misses: action 0 |
| 3 | `Octopus_WaitThenResetPhase` | 60 frames, then action 0 |
| 4 | `Octopus_EmergeThenGrab` | emerge and grab anyone adjacent; up 180 frames with no one: action 0 |

**State 0, phase 2 (`enum OctopusBehavior`, `sOctopusBehaviorHandlers`):** each step waits for
its control's `stepDone`, then installs the next control.

| # | handler | next |
|---|---|---|
| 0 | `Octopus_WaitForHold` | hold; nothing selects behavior 0 (the grab runs in state 3 and a grab that connects selects HOLD itself) |
| 1 | `Octopus_WaitThenThrow` | throw |
| 2 | `Octopus_WaitThenSlam` | slam |
| 3 / 4 | `Octopus_StayRetracted` / `Octopus_StayUntilIdle` | control drives it |
| 5 | `Octopus_WatchForNearbyPlayer` | shot, or action 1 after 300 frames |

**Measured** (`octopus-4855-capture-throw` and `octopus-grab-release`, three Octopuses in bank
0044 with `P` = 180, 8, 10; `probemem` on `Octopus_Update`): each started in action 1, went to
WATCH after 60 updates and back to action 1 after 300; from WATCH a shot (state 3, control
0x2D) of 61 updates, then action 4 under 0x29 (emerge). One grabbed (state 3, control 3), held
under 0x25 in phase 2 HOLD (`startPresses` = the player's counter at the start, 2 to 4) and
threw after 183 updates (behavior 2 under 0x26), then slammed for 121 (behavior 4 under 0x28),
waited 61 under the delay control (0x0E) in state 3 and went back to action 1. One with no one
in front stayed up 181 updates, sank (action 0 under 0x23) and rested 30. Someone adjacent while
hidden: action 2 under 0x29, then the grab. One hold ended after 153 updates in action 0, the
release branch of `Octopus_UpdateHold` (escape or a dead player). `captureFlags` stayed 0
throughout; behavior 0 never ran. Not reached: hits, defeat, script command 9, the withdrawn
steps.

**State 1 (`enum OctopusWithdrawnStep`, `sOctopusWithdrawnHandlers`):**
- 0 waits the `l` gate duration, then action 1.
- 2 hides it for good after the defeat (`Octopus_HideWithoutCollision`).
- 3 waits for the submerge after a hit (`Octopus_WithdrawWhenDone`).

**Controls (`enum OctopusControlKind`):**

| kind | control | numbers |
|---|---|---|
| 0x29 | `Octopus_Emerge` | sound 0x2A0, sprite priority 2 |
| 0x22 | `Octopus_UpdateActiveState` | up, collider on |
| 0x23 | `Octopus_Submerge` | |
| 3 | `Octopus_UpdateGrabAttack` | reaches on animation frame 3 after 6 frames (3 and duration scale 0x30 for palette variant 1); sound 0x1DD |
| 0x27 | `Octopus_RetractAfterGrab` | |
| 0x25 | `Octopus_UpdateHold` | squeeze every `interval` frames with attack 1; sound 0x1DE; ends after 180 frames |
| 0x26 | `Octopus_ThrowCapturedTarget` | `sOctopusThrowOffsets`; sound 0x1E0 |
| 0x28 | `Octopus_SlamCapturedTarget` | hits on frames 60 and 90 with attack 2 (sound 0xE6); camera shake 20 on frames 51-59 and 40 on 81-89; releases after 120 (sound 0x1DF) |
| 0x2D | `Octopus_ShootAtTarget` | effect toward the player with attack 0; sound 0x1E0; 60 frames |
| 0x2A | `Octopus_UpdateStagger` | hit animation, first frame held up to 17 frames; then submerge and withdrawn step 3 |

- Damage: `Octopus_OnDamage` plays sound 0x211 (0x13E for the variant) and starts the hit control unless motion flag 0x100 is set.
- Defeat: `Octopus_UpdateDefeat` spins it (`defeatMotion.spinSpeed`, at least 10) and lets it fall. On landing it plays sound 0x1D8, runs the drop script and defeat script, adds the bestiary entry and sends message 8 to `holderActorId`.

**Numbers a modder would change:**
- `P` (miss limit, squeeze interval, escape presses);
- the frame counts above (60, 30, 180, 300, slam 60/90/120);
- `sOctopusCaptureOffsets` / `sOctopusThrowOffsets`, the held target's place per animation frame;
- the attack slots: 0 shot, 1 squeeze, 2 slam.

**Unknowns:**
- `captureFlags` is only cleared.
- Nothing in the file sets `holderActorId`.
- `defeatMotion.unknown0` (6 bytes) is cleared and never read.
- `unknown63B`.
- Status bits 0x10000 (doubled range), 0x40000 (no target while grabbing) and 0x1000 (skip player) in `Octopus_FindNearbyPlayer`.
- Whether the "shot" effect is really a projectile (confidence low).
- `Octopus_UpdateIdleState` is never installed.
- `Octopus_FindNearbyPlayer` scans only slot 0 (docs/BUGS.md D35).

### Spider (`src/monsters/spider.c`, `include/monsters/spider.h`)

The Spider (スパイダー, category `MONSTER_CATEGORY_SPIDER`, sprite 0x528F) is a ChaseActor. It does
not attack in melee. It wanders a home route, runs away from whatever notices or hits it, and
(palette variants other than 0) shoots from range. Some spiders hang from the ceiling and drop, and
some walk back to the coffin when Django leaves it alone. Code 080A2048–080A5B54, data 08605EE0.

#### Layout
`struct Spider` (0x65C, `Spider_Create`) = `struct ChaseActor chase` plus `shotTarget`,
`wanderTimer`, `pauseFrames`, `flags` (`enum SpiderFlags`), `coffinTimer`, `routeProbe`,
`destination`. `RoomActor.shadow` points to `struct SpiderShadows` (terrain shadow, then the scaled
shadow the hanging spider casts; `Spider_UpdateDrop`, `Spider_Destroy`).

#### Creation (`Spider_Init`)
| Keyword | Effect |
|---|---|
| `'f'` | Drop height. If nonzero the spider starts in state 3 with control `Spider_UpdateDrop` (`SPIDER_CONTROL_DROP`), `heightOffset` = value, bounce 2, a scaled shadow, `SPIDER_HIDDEN`. |
| `'T'` | `SPIDER_SLOWDOWN_ENABLED`: world flag 0x20 slows it (`Spider_UpdateLightSlowdown`). |
| `'S'` | Hidden on creation (`SceneActorPlacement_HideActor`). |

Profile `SceneActorProfiles_FindOrAdd(2, 0)`; palette `MonsterInit_ReadPalette(actor, 0xC8, 0x192)`.
Body box 0xA0×0x80×0xA0, attack box 0x40×0x64×0x40, both raised 0x80 (`Spider_InitColliders`).
`Spider_InstallContact` picks the noticing predicate by palette: variant 0
`Spider_WatchForNearbyPlayer` (retreat only), others `Spider_WatchForPlayerAhead` (retreat or shoot).
Without `'f'` it starts walking after 60 frames (`SceneActorReaction_RestoreAlternateAfterDelay`).

#### Behaviors (state 0, `sSpiderActionHandlers`, `enum SpiderBehavior`)
| # | Name | Step | What happens |
|---|---|---|---|
| 0–3 | shared route steps | `SceneActorRoute_*` | scripted route movement |
| 5 | IDLE | `Spider_UpdateIdleWander` | stand 60 frames, pick a random home waypoint, then pause (variant 0: 3 in 4; others 1 in 8) or walk; routing to the coffin, pause near it |
| 6 | NAVIGATE_TURN | `Spider_WaitForNavigateTurn` | finish a turn, then walk |
| 7 | NAVIGATE | `Spider_UpdateProbeNavigation` | walk to the route goal; `Spider_UpdateWanderGoal` |
| 12 | RETREAT | `Spider_UpdateRetreat` | run to a waypoint away from the target |
| 13 | RETREAT_TURN | `Spider_WaitForRetreatTurn` | turn during a retreat |
| 15 | PAUSE | `Spider_TickActionUntilComplete` | control `Spider_Pause` |
| 16 | SHOOT | `Spider_WaitForShot` | control `Spider_UpdateShotWindup` |
4, 8 and 14 are empty. Withdrawn callbacks (`sSpiderCallbacks294`) are the shared timed-state set.

**Measured** (`bank0002-skeleton-encounter`, two variant-0 Spiders, `probemem` on
`Spider_OnUpdate`, 9,490 updates): each walked (TURN 6 → NAVIGATE 7, `wanderTimer` from 120
down), stood in IDLE, and after 60 updates paused (15 under control 0x22) for `pauseFrames`
updates (60 + random, read 76 to 176) or walked on. After the pause it waited 60 updates in
state 3 under control 0x0E (`SPIDER_CONTROL_DELAYED_RESTORE`) and then walked (behavior 7) or,
when the sprite at its feet could not be placed, stood again (behavior 5). One Spider retreated for 300
updates (what it noticed was not probed; RETREAT 12 under the gate control 0x1A, alternating with
RETREAT_TURN 13), then walked again. Not reached: shots (variant 0 does not shoot), hits, defeat,
the drop, the coffin route, the light slowdown, pursuit.

#### Callback slots (`MonsterInit_InstallAnimationCallbacks`)
turn `Spider_OnTurn`, walk `Spider_OnWalk`, stand `Spider_OnStand`, reaction (hit knockback)
`Spider_UpdateHitKnockback`, defeat `Spider_UpdateDefeat`, spotted `Spider_RetreatFromSpotted`,
hit `Spider_OnHit`, animation events `Spider_GetAnimationEvent` (sound 0x1E6 per step frame).
Retreat gate control `Spider_WaitForRetreatGate` (`group.common.gate.control`).

#### Flows
* **Noticing** (`Spider_WatchForPlayerAhead`): a player ahead within ±32 angle, height ≤255 and
  2× the tracking limit. Squared distance ≤0x3FFF: retreat (`Spider_BeginRetreat`). Farther:
  behavior 16 with control `SPIDER_CONTROL_SHOT_WINDUP`.
* **Shot** (`Spider_UpdateShotWindup`): animation `SPIDER_ANIM_SHOOT`; on sequence frame 3 sound
  0x114 and `SceneColliderEffect_SpawnAimedSprite` with attack set 1 at `shotTarget`; after 60
  frames and the animation's end it retreats.
* **Retreat** (`Spider_BeginRetreat`): `Spider_SelectRouteEntryAwayFromTarget` takes the first
  home waypoint with a negative dot product against the target direction (random otherwise,
  `Spider_SelectRandomEntry`), arms the gate; `Spider_WaitForRetreatGate` returns to behavior 7
  when `gate.counter` reaches 0.
* **Hit** (`Spider_OnHit`): sound 0x211 or 0x112 (`reactionSoundVariant`), control
  `SPIDER_CONTROL_HIT`, state 3; `Spider_UpdateHitKnockback` plays `SPIDER_ANIM_HURT`, clears
  pursuit and coffin flags, and retreats when the displacement ends.
* **Defeat** (`Spider_UpdateDefeat`): blink 10/30, `defeatScript` with 8 values, bestiary unlock
  unless category 11–13, drop script unless state flag 0x400, then state 1 with
  `SPIDER_CONTROL_DEFEATED`.
* **Drop** (`Spider_UpdateDrop`): hidden and out of contact until airborne motion sets status 0x10,
  then shows, stands 20 frames and walks.
* **Coffin** (`Spider_UpdateCoffinTimer`, `Spider_TryRouteToCoffin`, `Spider_IsNearCoffin`):
  on variants other than 1, while the coffin (TetherActor) is in state 1 with parameter −1, every
  300 frames the spider routes to it (`SPIDER_TETHER_PENDING`, behavior 7, duration scale 16).
  Within 0x40 it pauses (`Spider_Pause`).
* **Light slowdown** (`Spider_UpdateLightSlowdown`): with `'T'` and world flag 0x20 (Ghost names it
  the light flag) the spider walks at duration scale 64/5 (`SPIDER_SLOWED`).
* **Pursuit** (scene command 6, `Spider_BeginPlayerPursuit`): target player 0 if on the nav mesh,
  behavior 7, scale 64/3, `SPIDER_PURSUING_PLAYER`; `Spider_UpdatePursuitFlag` clears it when the
  player leaves control.

#### Modder numbers
| Number | Where |
|---|---|
| wander probe every 30 frames, distance 256–1279, heading ±63 | `Spider_UpdateWanderGoal` |
| wander cooldown 120 (60 when slowed); scale 16 one time in 4, else 64 | `Spider_UpdateWanderGoal` |
| pause 60 + (rand & 0x7F) frames | `Spider_UpdateIdleWander` (inline `Spider_BeginPause`) |
| pause → walk: variant 0 always if it can place its sprite, else 1 in 4 | `Spider_Pause` |
| coffin period 300, coffin radius 0x40 | `Spider_UpdateCoffinTimer`, `Spider_UpdateIdleWander` |
| shot fires on frame 3, retreat after 60 frames | `Spider_UpdateShotWindup` |
| close-player threshold 0x3FFF squared | `Spider_WatchForPlayerAhead` |

#### Unknowns
* What `SceneActorControl_CreateFromPosition` leaves at a variant-0 spider's feet in `Spider_Pause`
  (a web? not measured). `SPIDER_ANIM_PAUSE` (slot 14) is low confidence.
* `RoomActor.unknown2BA` (random byte, then 1) written by `Spider_UpdateDefeat`.
* Body-contact flag 0x1000 in `Spider_OnBodyContact` and attack flags 0x4000/0x100/0x20 are unnamed.
* Bug N3/L13 (`docs/BUGS.md`): `Spider_SelectRouteEntryAwayFromTarget` with no target.

### Crow (`src/monsters/crow.c`, `include/monsters/crow.h`)

The Crow (category `MONSTER_CATEGORY_CROW` 0x13, sprite 0x5A6E) is a registry monster:
`struct Crow` (0x43C bytes, `Crow_Create`) is `RoomActor` plus the members in `crow.h`. It
stands and pecks on the ground, hops inside its home cell, takes off when it notices the
player, then circles the player and dives at them over and over. It never lands again until the
room resets it (`Crow_ResetGroundState`). Code 0809ED00–080A2048.

#### Creation and script keywords (`Crow_Init`, `Crow_ReadSpawnScript`)
| Keyword | Effect |
|---|---|
| `'P'` | five values: `circleRange` (stored squared), `speed`, `diveSpeed` (at least 26), `circleTime` (plus 0–63 at random), and a nonzero fifth value sets `CROW_FLAG_WAIT_FOR_SCRIPT` |
| `'d'` | the heading |
| `'p'` | the home position (`storedPosition`, `homeCell`, `groundHeight`); the crow starts on the ground below it |
| `'C'` | the variant (`RoomActor.paletteOffset`, palette base 0x1CB) |
| `'S'` | hidden on creation |

Profile `SceneActorProfiles_FindOrAdd(MONSTER_CATEGORY_CROW, 0)` (`Crow_InitProfile`). Body
collider 0x2A×0x80×0x2A, attack collider 0x10×0x5C×0x10 with attack record 0
(`Crow_InitColliders`). It starts in action 0 under control 0 (standing). Variant 1 flies
straight for 24 frames instead of 40 and turns every 2 frames instead of 4.

#### Actions (state 0, phase 0: `sCrowActionHandlers`, `enum CrowAction`)
| # | Name | Function | What happens |
|---|---|---|---|
| 0 | WAIT_ON_GROUND | `Crow_WaitOnGround` | stand (control 0, `Crow_PlayStandingAnimation` pecks every 90 frames, +40 frames each) for `groundWaitTime` 20–147 frames, then hop; each frame `Crow_TryNoticePlayer` |
| 1 | CIRCLE | `Crow_SteerAroundPlayer` | fly at `speed`, turning every `turnDelay` frames: sideways inside `circleRange`, toward the player outside; after `circleTime`, line up and dive (behavior 0) |
| 2 | HOP | `Crow_HopWithinHomeCell` | one hop (speed 1–8, up 14, gravity 2) inside the home cell, then action 0 |
| 3 | TAKE_OFF | `Crow_TakeOff` | control 0x23 (`Crow_PlayTakeOffAnimation`, a jump and wing beats with sound) while `Crow_UpdateHeight` lifts it `CROW_FLIGHT_HEIGHT` (0x118); then the dive |
| 4 | FLY_STRAIGHT | `Crow_FlyStraight` | fly ahead 40 (or 24) frames, then circle |

Taking off: `Crow_TryNoticePlayer` (the `contactQuery`; player in sight, within 0x200
vertically, nearer than `tracking.limit`) raises reaction flag 0x80; the shared code then calls
`Crow_TakeOffOnNotice` (the `reactionGate`), which enters action 3 with status 0x100000
(flying). Script command 6 (`Crow_ScriptTakeOff`) does the same at once and clears
`CROW_FLAG_WAIT_FOR_SCRIPT`.

#### The dive (state 0, phase 2: `sCrowBehaviorHandlers`, `enum CrowBehavior`)
| # | Name | Function | What happens |
|---|---|---|---|
| 0 | RISE_BEFORE_DIVE | `Crow_RiseBeforeDive` | control 0x26; rise 30 a frame, halved every 4 frames, then dive. Over a cell with flags 0x42 it does not rise and flies straight after 20 frames |
| 1 | DIVE | `Crow_Dive` | control 0x25; aim at where the player stands now (`curveSubject`), horizontal speed `diveSpeed`, sound 247; within 32 of the target, or blocked (`CROW_FLAG_BLOCKED`), pull up at twice `diveSpeed` |
| 2 | CLIMB | `Crow_ClimbAfterDive` | control 1; turn around, climb back to flight height; after 80 frames and within 16 of it, circle (action 1) |

Every frame `Crow_OnUpdate` runs `Crow_UpdateHeight` (take-off sine rise, ±2 a frame
correction toward 0x118 above the ground, wing-beat bob), the state callback, the control and
`Crow_StopAtRaisedTerrain` (a dive that would enter higher ground stops and sets
`CROW_FLAG_BLOCKED`). While circling, the sprite is drawn affine, rotated to the heading
(`DISPLAY_SPRITE_AFFINE`).

#### Controls (`enum CrowControlKind`) and animation slots (`enum CrowAnimationSlot`)
Controls: 0 stand, 1 fly, 2 turn, 0x23 take-off, 0x25 dive, 0x26 rise. Animation slots: 0 stand,
1 fly, 2 turn, 3 hit, 10 defeat, 14 flap, 15 peck, 16 take-off.

#### Hits and defeat (read, not measured: low confidence)
`Crow_RecoverFromDisplacement` (the hit reaction): hit animation for the knockback, at least 30
frames, then 10 more frames of immunity, the attack collider back on, circle again.
`Crow_OnBodyContact` lowers the power of what touches the body by 0–15, to at least 20.
`Crow_UpdateDefeat`: defeat animation, body collider off, blink 10/30, `defeatScript` with 8
values, Monster Book entry, drop script, then withdrawn (state 1, behavior 2).

#### Measured
`staged-registry-crows` (save 0042, `probemem` on `Crow_OnUpdate`, four crows, variant 1, health
38, `'P'` = 512, 24, 30, 107). Action 0 alternated with 15-frame hops (action 2) after waits of
40–180 frames. Take-off (action 3, control 16 then 0x23) lasted 118–119 frames and raised
`heightOffset` from 768 to 1049 (+0x118). The dive (behavior 1, control 0x25) brought the crow to
about 0x22 from its target; the climb (behavior 2, control 1) lasted 81 frames, then action 1
(control 2) and action 4 (control 1, 25–26 frames), repeating. Behavior 0 was entered six
times, each over a 0x42 cell: 21 frames, then action 4; the rise-then-dive path was not seen.
`field3EE`/`field3EF` stayed 0. Not reached: hits, defeat (the staged script set health to 0),
script command 6, `CROW_FLAG_WAIT_FOR_SCRIPT`.

#### Numbers a modder would change
| Number | Where |
|---|---|
| flight height 0x118, ±2 a frame correction past 16 | `CROW_FLIGHT_HEIGHT`, `Crow_UpdateHeight` |
| wait 20–147 frames, peck every 90 adds 40 | `Crow_WaitOnGround`, `Crow_PlayStandingAnimation` |
| straight flight 40 frames (variant 1: 24) | `Crow_FlyStraight` |
| line-up tolerance 11, give up after 20 steps, too-close 0x7D00 squared | `Crow_SteerAroundPlayer` |
| rise 30, halved every 4 frames; dive minimum speed 26; pull-up 2× | `Crow_RiseBeforeDive`, `Crow_ReadSpawnScript`, `Crow_Dive` |
| climb at least 80 frames | `Crow_ClimbAfterDive` |
| noticing: 0x200 vertical | `Crow_TryNoticePlayer` |

#### Unknowns
* `field3EE`, `field3EF` (only zeroed; the Bat, also 0x43C bytes, keeps `fadeFrame` there),
  `unknown3E5`, `unknown404`; `curveStart`/`curveEnd` are zeroed and never read.
* `CROW_FLAG_UNUSED_1`: cleared, never set.
* Cell flag 2 in the 0x42 test of `Crow_RiseBeforeDive` (0x40 is `TERRAIN_CELL_BLOCKS_MOVEMENT`).
* `Crow_Update` reaches the player's target through a raw view of `Player` (the player lane's
  struct).

### Mimic (`src/monsters/mimic.c`, `include/monsters/mimic.h`)

The Mimic (category `MONSTER_CATEGORY_MIMIC` 10, sprite 0x3876) is a treasure chest. It sits
closed until a hit takes its health below half or a player presses A next to it. Then it
leaps after its target, again and again. When it gives up, it shows the "gave up" bubble,
leaps home and closes. `struct Mimic` (0x664 bytes, `Mimic_Create`) is a `ChaseActor` with a
route probe, plus `origin`/`originCell` (home), `flags` (`enum MimicFlag`), `leapSpeed` and
`wakeHealth`. Code 080E6848–080E98A4, all in `mimic.c` (the ROM places the Mimic right after
the Dog; its first five actions used to sit at the end of `dog.c` behind views of `struct
Mimic`, and now read `struct Mimic` itself). Its init is a copy of the Dog's (`MimicInit_InitializeBody`
even keeps the Dog's movement-probe size test). Its action table uses the Dog's slots for the
shared route steps.

#### Creation and script keywords (`Mimic_Init`)
Besides the shared MonsterInit keywords (`'A'` health and body stats, `'l'` limits and chase
gate, `'M'`, `'N'`, `'F'`, `'R'`, `'X'`, `'K'`, `'V'`, `'H'`, `'L'`, `'b'`):

| Keyword | Effect |
|---|---|
| `'d'` | heading |
| `'s'` | `leapSpeed` (default 10) |
| `'p'` | home position (`origin`, `originCell`), on the ground |
| `'C'` | variant (palette base 0x304, bank 0x306) |
| `'S'` | hidden on creation |
| `'f'` | drop height: it starts in the air, falling closed (state 3, control 0x26 `Mimic_PlayDrop`) |

`wakeHealth` = half the starting health. Attack collider 50×30×50 raised 40 (the lid); body
80×120×80 raised 120 (`Mimic_InitColliders`). It starts closed: action 0, control 0.

#### Actions (state 0, phase 0: `sMimicActionHandlers`, `enum MimicAction`)
| # | Name | Function | What happens |
|---|---|---|---|
| 0 | WAIT_CLOSED | `Mimic_WaitClosed` | closed (control 0, `Mimic_PlayClosed`, attack collider off); each frame `Mimic_LookForPlayer` |
| 2 | OPEN | `Mimic_Open` | open (control 1, `Mimic_PlayOpen`, attack collider on), then leap |
| 8 | RETURN_AFTER_HIT | `Mimic_ReturnAfterHit` | after 30 frames: the bubble, mark the way home, delayed restore (low confidence) |
| 15 | LEAP | `Mimic_Leap` | one leap (control 0x23, `Mimic_PlayLeap`), then land |
| 16 | LAND | `Mimic_Land` | land (control 0x24, `Mimic_PlayLanding`); home and returning: close (action 0); target gone: state 3; else leap |
| 17 | GIVE_UP | `Mimic_GiveUpChase` | drop the target, mark the way home, close, the "gave up" bubble at frame 160 (control 0x25, `Mimic_PlayGiveUp`), then open and leap home |

Entries 1, 3, 5–7, 9 and 10 are the shared route steps. Entries 4 and 11–14 are empty. Alert
phase 0 is `Mimic_WakeOnAlert` (start the chase, open).

#### Waking and the chase
* **Noticing** (`Mimic_LookForPlayer`, the `contactQuery`): the lid touched something
  (`Mimic_OnAttackContact` stored its id), or a present player within 96 is pressing A
  (`Mimic_FindPlayerOpening`; in single play only within 0x200 vertically), or, after the
  first notice, a reachable target nearer than `tracking.limit`. Any of these raises reaction
  flag 0x80. The reactionGate `Mimic_OnNotice` then enters the alert phase (phase 1) when
  still and on the ground, or starts the chase at once.
* **Hits** (`Mimic_OnHit`): sound 0x211 (or 0x13E). A knockback hit (hit flags 0xC0000) plays
  `Mimic_RecoverFromHit` (control 0x12: hit animation, then face the player and open). Any
  other hit wakes it (reaction flag 0x80) once health is below `wakeHealth`, or while it is
  returning home.
* **The leap** (`Mimic_PlayLeap`): a route to the target (`Mimic_RouteToTarget`), or home while
  `MIMIC_FLAG_RETURN_HOME` is set (`Mimic_RouteHome`). Off the middle of its cell by more than
  0x40 across the heading, it first hops at speed 4 toward the middle. Otherwise it leaps toward
  the route goal at `leapSpeed` − 2 plus 0–3, 24 up, sound 0x1B2.
* **Giving up** (`Mimic_GiveUpWhenGateExpires`, after every control): when the chase gate
  (keyword `'l'` third value) runs out, it drops the target and goes to action 17. So does
  `Mimic_RouteHome` when no route exists, and so does `Mimic_AbandonTarget`.
* **Defeat** (`Mimic_UpdateDefeat`): the defeat animation, sparks every 2 frames and sound 0x16E
  every 4 from frame 20, a 10/30 blink, then withdrawn and hidden (state 1, behavior 2), the
  drop script, the defeat script with 8 values, and the Monster Book entry.

#### Controls and animation slots (`mimic.h`)
Controls: 0 closed, 1 open, 0x23 leap, 0x24 land, 0x25 give up, 0x26 drop; 0x12 is the shared
hit reaction. Animation slots: 0 closed, 3 hit, 10 defeat, 14 leap, 15 land shut, 16 open (15
and 16 low confidence).

#### Measured
* `pilot-screamer-mimic` (save 0042, room 4776, `probemem` on `Mimic_OnUpdate`, health 570,
  `wakeHealth` 0x11D = 285, `leapSpeed` 16). Three sword hits took health to 445, 316 and 204.
  The first two left it closed in action 0. After the third it spent one frame in phase 1
  (control 0x10), 18 frames in action 2 (control 1), then alternated action 15 (control 0x23,
  24 frames) and action 16 (control 0x24, 18 frames) until the run ended.
* `staged-registry-mimic`: scripted controls 12 and 7 in state 3, then health 0 under control
  0x11, then withdrawn (1, 0, 2) 63 frames later.
* Not reached: the give-up, the return home, the A-button wake, knockback hits, the drop, link
  play.

#### Numbers a modder would change
| Number | Where |
|---|---|
| wake below half health (`wakeHealth`) | `Mimic_Init`, `Mimic_OnHit` |
| A-press wake radius 96 (squared 0x2400) | `Mimic_FindPlayerOpening` |
| leap speed `'s'` − 2 + 0..3, height 24 | `Mimic_PlayLeap` |
| re-centering hop over 0x40 off the cell middle, speed 4 | `Mimic_PlayLeap` |
| gave-up bubble at frame 160 | `Mimic_PlayGiveUp` |
| defeat sparks from frame 20 | `Mimic_UpdateDefeat` |

#### Unknowns
* `Mimic.timer` (only zeroed) and `unknown65F`.
* Who enters action 8 (`Mimic_ReturnAfterHit`); `Mimic_UpdateIdleState` is empty and never
  installed.
* Status bit 0x10 (landed), read by `Mimic_PlayLeap` and `Mimic_PlayDrop`, is not named in
  `RoomActor`.
* `Mimic_FindPlayerOpening` reaches `Player` +0x24 through a raw view (player lane).

### Ghoul (`src/monsters/ghoul_states.c`, `ghoul_reactions.c`, `ghoul.c`, `include/monsters/ghoul.h`)

The Ghoul (category 4, profile 4) walks its route. It pursues the player through the shared
gate pursuit and throws discs (`ghoul_disc.h`) from range. Knocked down, it gets up again;
hidden, it rises and revives at full health. `struct Ghoul` (`ghoul.h`) is a `ChaseActor` plus a
delayed script (keyword `'x'`), disc state (`discFlags`, `discTargets`, `discCooldown`,
`discInterval`, `discGroundTime`), `routeDelay`, `recoveryDelay` and a route probe. Code
08085D58–0808E208. The unit that was `bat_restore.c` is Ghoul code and is now
`ghoul_reactions.c`: its seven functions are installed only by `Ghoul_Init` and the Ghoul's
own controls.

#### Creation and script keywords (`Ghoul_Init`)
The shared pursuit keywords (`MonsterInit_LoadPursuitBody`), then:

| Keyword | Effect |
|---|---|
| `'P'` | `discGroundTime` (default 120): how many frames each thrown disc stays on the ground before it blinks out (`SunDiscPool_SpawnDisc` stores it as the disc's `timer`; `SunDiscEffect_Update`, disc state 3, counts it down and then ends the disc); `recoveryDelay` (default 120); `discInterval` |
| `'x'` | a script and its delay, run once (`Ghoul_ReadDelayedScript`, `Ghoul_TickDelayedScript`) |
| `'S'` | hidden on creation |

Palette 0x192. Body collider 0x40×0x80×0x40 and attack collider 0x40×0x64×0x40, both raised 0x80
(`Ghoul_InitCollision`). It starts in action 0 under control 0.

#### Callback slots
`MonsterInit_InstallAnimationCallbacks`:
* onUpdate `Ghoul_Update`; animation events `Ghoul_GetAnimationEvent`.
* turn (control 2) `Ghoul_TurnTowardRoute`; walk (control 1) `Ghoul_UpdateIdleState`; stand
  (control 0) `Ghoul_UpdateStandingState`.
* hidden `Ghoul_RiseAfterHiding`; reaction `Ghoul_RecoverFromHit`; defeat `Ghoul_UpdateDefeat`.

The chase group (`MonsterInit_InitializeGroupWithBounds`) adds:
* downed `Ghoul_UpdateDowned` and returnToRoute `Ghoul_ReturnToRoute`;
* recover `SceneActorReaction_BeginTargetRecovery` and animate `Ghoul_OnGroupAnimate`.

#### Actions (state 0, phase 0: `sGhoulActionHandlers`, `enum GhoulAction`)
* Entries 0–14 are the shared route steps (4 is empty). Among them: 2 walks the route, 7 walks
  to a goal, and 12 is the gate pursuit (`SceneActorReaction_UpdateContactRoute`, control 0x1A).
* The Ghoul's own entries:
  * 15 RETREAT (`Ghoul_UpdateProbeApproach`): runs to the retreat point.
  * 16 `SceneActorControl_RestartOrAdvance`.
  * 17 WAIT_FOR_ROUTE (`Ghoul_WaitForRouteResult`).
* Alert phase: 0 `Ghoul_UpdateScriptedAction` (control 10, the alert pose) and 1
  `Ghoul_ResumeDelayedChase`.
* Phase 2, behavior 0 (`GHOUL_BEHAVIOR_AIMED_DISC`, `Ghoul_UpdateAimedDiscControl`): throw a
  disc (control 0x23, `Ghoul_UpdateAimedDiscThrow`, which launches it on the throw animation's
  sixth cel at the two `discTargets`). `discCooldown` is then set to `discInterval`. After
  `recoveryDelay` frames in state 3 it resumes the gate pursuit (action 12).
* After a throw with `GHOUL_DISC_RETREAT_READY` set, `Ghoul_StartRetreat` (control 0x24) picks a
  point behind the target (`Ghoul_SelectRetreatRoutePoint`) and runs there (action 15).

#### Down, revival and defeat
* **Downed** (`Ghoul_UpdateDowned`, animation 8): a bubble every 60 frames. When the down
  timer (`group.field5C6`) runs out it gets up (control 6, `Ghoul_GetUp`, animation 7,
  done after 120 frames). Then `Ghoul_ReturnToRoute` plays animation 12 for 60 frames and
  resumes the pursuit or the route.
* **Hidden** (`Ghoul_RiseAfterHiding`): no shadow, then after 26 frames animation 9 and
  `Ghoul_Revive` (control 0xD): the state saved before, full health (`defaultHealth`), sound
  0xEE. Measured (review, `staged-registry-ghoul`): control 0xD ran 80 frames and ended with
  health back at its full 110, then action 0.
* **Hit** (`Ghoul_RecoverFromHit`): the shared stagger recoil with sparks. Then
  `Ghoul_RecoverFromLanding` (control 0x14) if the hit left it airborne, the gate pursuit if it
  was chasing, or pursuit of the player.
* **Defeat** (`Ghoul_UpdateDefeat`): sparks every 12 frames, a six-spark burst, the defeat
  script, then withdrawn and hidden.

#### Measured
`pilot-white-forest-ghoul` (save 0029, room 3917, `probemem` on `Ghoul_Update`, health 175,
`discInterval` 120, `discGroundTime` 80, `recoveryDelay` 180):
1. Action 0, then action 1 under control 2 for 31 frames.
2. Action 2 (walk, control 1) for 173 frames.
3. The alert phase (phase 1, control 0x10, then 10) for 29 frames.
4. Action 12 under control 0x1A, where a hit took it to 109.
5. Phase 2 behavior 0 under control 0x23, with `discCooldown` counting down from 119. Two more
   hits took it to 40 and then below 0.
6. Defeat: state 3, control 0x11 for 60 frames, then withdrawn (1, 0, 2).

Not reached: the retreat, the downed and get-up sequence, the delayed script, the life of a
thrown disc (no recipe throws one after the probes start). The revival was measured in the
review (see "Down, revival and defeat").

#### Numbers a modder would change
| Number | Where |
|---|---|
| `'P'`: disc interval, recovery delay (default 120) | `Ghoul_Init` |
| downed bubble every 60 frames; get-up 120 frames | `Ghoul_UpdateDowned`, `Ghoul_GetUp` |
| return-to-route pause 60 frames | `Ghoul_ReturnToRoute` |
| rise 26 frames after hiding | `Ghoul_RiseAfterHiding` |

#### Unknowns
* `routeDelay`, `unknown62A`, `unknown641`; `group.field5C6` (the down timer).
* `Ghoul_OnGroupAnimate` (animation 5, cels 2–7 looping) and animation 12 (low confidence).
* Raw `Player` views in `Ghoul_UpdateAimedDiscThrow` and the recoveries (player lane).

### Bat (`src/monsters/bat.c`; the rest in `src/scene/actor/control/`)

The Bat (category `MONSTER_CATEGORY_BAT` 0x12, sprite 0xDA6D, `struct Bat` in
`include/monsters/bat.h`, 0x43C bytes) is read end to end in
[scene.md, "The Bat, a whole class read end to end"](scene.md): its flags (`enum BatFlags`),
tables, roost, take-off, curve flight, bite, retreat, dive, fades and script commands. Only
`Bat_Init` and `Bat_Create` live in `src/monsters/bat.c`.
* `Bat_Init` reads the shared keywords (`'M'`, `'N'`, `'A'`, `'l'`, `'b'`, `'F'`, `'R'`, `'X'`,
  `'K'`, `'V'`, `'H'`) and its own:
  * `'g'`: `attackInterval` (default 60) and `maxElapsed` (default 3).
  * `'E'`: faces 0x40 instead of 0.
  * `'p'`: home position, plus 0x80 along the facing.
  * `'C'`: palette (0x2D2).
  * `'S'`: hidden. `'T'`: start roosting (`BAT_FLAG_ROOSTING`, no shadow).
* Without `'T'` it starts flying (`Bat_RestartFlight`). The actions are `enum BatAction`
  (`bat.h`): 0 roost, 1 turn to heading, 3 take off, 4 random drift.
* `Bat_Update` / `Bat_OnUpdate` are the registry update and the per-frame update. The
  `Bat_*` functions that used to sit in `bat_restore.c` were Ghoul code (see "Ghoul").

**Measured (this pass).** `staged-registry-bat` (save 0019, room 3363, `probemem` on
`Bat_OnUpdate`, `attackInterval` 180):
1. Scripted states (2, 0, 3) and (2, 0, 2) under control 1.
2. State 3 under control 12 for 382 frames.
3. One frame of action 1, then the curve flight (0, 2, 0) under control 1, for 457 frames,
   until the staged script set health to 0.

The scene pass measured scene 4148 (roost, take-off 14 frames, bites and retreats; see
scene.md).

### Bee (`src/monsters/bee.c`, `include/monsters/bee.h`)

The Bee (registry key E131, `struct Bee`, 0x490 bytes) is a ChaseActor that flies and dives at
the player. Rooms place Bees through the enemy-spawner GCL library: `spawn_bee_1..3`
(procedures 1557–1559, enemy kinds 38–40, variants `'C'` 0, 2, 1) create `chara E131`, and the
spawners 1554–1556 that call them are reached from ten scenes: Ancient Tree 3504, 3516, 3651,
3675, 3718, 3724, White Forest 3905, Pirate Island 4821 and Dark Castle B 5634, 5657
(`tools/assets/gclfiles.py enemy_spawners`). The stage scan (`tools/assets/stages.py`) misses
them because they come from the spawner library, not from a scene's own `chara` lines. No bank
save starts in one of those rooms, so the Bee was measured in a staged room.
* `Bee_Update` is the registry update: it tracks the player and runs the active callbacks.
  `Bee_OnUpdate` is the per-frame update (ground height, state callback, control, timers).
* Its attack is the state 0 phase 2 behavior table (`enum BeeBehavior`, `Bee_InitBehaviorHandlers`):

| Behavior | Function | Control | What it does |
|---|---|---|---|
| 0 wander | `Bee_Wander` | 1 (`onAlternateEntry`) | flies a nine-point curve 512 away in a random direction. With `BEE_FLAG_FLEE` set, the curve is 320 long and points away from the player. After `routeCooldown`, a detected player starts the wind-up (2), or the hover (1) while `behaviorCooldown` runs |
| 1 hover | `Bee_HoverBeforeFleeing` | 1 | faces the player for 30 frames, then wanders with `BEE_FLAG_FLEE` and `routeCooldown` 60 |
| 2 wind-up | `Bee_WindUpDive` | 0x25 `Bee_PlayWindUp` (animation 14) | 40 frames, then the dive once the animation restarts |
| 3 dive | `Bee_DiveAtPlayer` | 0x26 `Bee_PlayDive` (animation 5) | sound 0x3C8. Flies at the player's position from the start of the dive, at speed 24, until the animation ends. Arms `behaviorCooldown` from `behaviorDelay` |
| 4 recoil | `Bee_RecoilFromDive` | 0x27 `Bee_UpdateFacingAnimation` | drifts back from the player for 30 frames, then wanders |

* A hit runs the stagger control (`Bee_UpdateMovementStop`). After it, the Bee also wanders
  away with `BEE_FLAG_FLEE`.
* The reaction table (`Bee_InitReactionHandlers`) is the scripted set. Its entry 6,
  `Bee_FollowAnchorRoute`, circles an anchor subject.

**Measured (this pass).** No recipe reaches a Bee room, so `build/rm2/bee_stage.py` (not
committed) wrote one. It spawns a Bee with its catalog options 100 east of the player in the quiet bank room
(save 0063, GCL `chara E131` through `covblock`, as `stage_specs.monster_spec` does) and runs
`probemem` on `Bee_Update`. The cycle repeated six times in 1,295 frames:
1. Wander: 1 frame.
2. Wind-up: 48 frames under 0x25.
3. Dive: 9 frames under 0x26.
4. Recoil: 31 frames under 0x27.
5. Wander: 1 frame.
6. Hover: 32 frames.
7. Fleeing wander: 62 frames, which is `routeCooldown` 60 plus the step frames.

Not measured: the hit, the defeat, and the anchor route.

The staging is sound for the cycle. It passes the options `spawn_bee_1` gives literally (`'C'`,
`'H'`, `'I'`, `'K'`, `'M'`, `'P'` 60, 60, `'e'` 768, `'n'` 16); the ones the spawner computes
from the enemy level (`'A'` health and body stats, `'a'` attack records, `'X'`, `'V'`) and the
spawner bookkeeping (`'G'` script arguments, `'D'` drop) are left at their defaults. Those set
health, damage and drops, not the behavior timers. The review re-ran it: the dive's motion
vector grows by 23 a frame for its 9 frames (speed 24 in `Bee_DiveAtPlayer`, less the sine
table's truncation).

### Sword (`src/monsters/sword/`, `include/monsters/sword/`)

Room scripts create the Sword like other monsters, through the registry (GCL key DB8D,
`Sword_Create`), but the object is a plain task, not a `RoomActor`: `Sword_Create` (080F752C) allocates one
`struct SwordTask` (0xDA4 bytes) with four `SwordComponent` swords. Its code is one contiguous
ROM run, 080F1C08..080F757C. This pass moved the first part into `src/monsters/sword/`.
* What moved: the tail of the old `ivy.c` (now `sword_task.c`, 080F1C08..080F2700), the
  `ColorPulse_*` / `PhaseObject_*` files, `child_group.c` (now `sword_child_group.c`) and
  `ivy_child.c` (now `sword_child.c`).
* All of it was renamed to `Sword_*`: 69 functions that were `Ivy_*`, `ColorPulse_*`,
  `PhaseObject_*`, `ChildGroup_*`, `Armor_*`, `SceneActor_*`, `ActorPhase_*`,
  `TargetMotion_*` and `IvyChild_*`.
* `ivy.c` now ends at `Ivy_Create`.

`struct PhaseObject` (`include/monsters/sword/phase_object.h`) is still a second view of
`struct SwordTask` (same 0xDA4 bytes, same offsets). Folding it into `SwordTask` is not done:
`PhaseObject` splits the members differently (`PhaseEntry`, `PhaseSegment`, `PhaseObjectMode`)
from `SwordComponent`, so the fold rewrites about 25 units. It is listed for the next Sword pass.

* **State.** `SwordTask.state` (`groupMode.active`) picks `Sword_OnUpdateIdle` (0) or
  `Sword_UpdateActions` (1), which runs `update` and `secondaryUpdate` (`Sword_DispatchState`).
  Control flag 0x10 stops the dispatch.
* **Mode.** `SwordTask.phase` (`groupMode.mode`) is `enum SwordTaskMode`. It is set with each
  new `update` through `PhaseObject_EnterMode`:
  * 0 bob, 1 inactive, 2 approach, 3 orbit, 4 land, 5 attack, 7 jitter.
  * The color pulse (`phaseUpdate`: `Sword_RampColorRed` .. `Sword_FadeRed`) runs alongside.

**Measured (this pass).** `pirate-island-sword` (save 0041), `probemem` on `Sword_UpdateTask`,
with the player standing still and the health untouched at 1406. The sequence of `update`
functions, all in state 1:

| Frames | `update` | Mode | Other |
|---|---|---|---|
| 32 | `Sword_WaitForTrailingMembers` | 0 | |
| 259 | `Sword_UpdateTrailingMembers` | 0 | |
| 150 | `Sword_UpdateTimedOscillation` | 0 | `scatterDelay` 150 |
| 142 | `Sword_UpdateLandingState` | 4 | |
| rest of run | `Sword_UpdateAlternatingCallbacks` | 5 | `attackUpdate` = `Sword_UpdateSpinningLungeAttack`; the first component's phase cycles 0, 1, 4 |

Modes 1, 2, 3 and 7, the damage path and the defeat are from the code only (low confidence).
