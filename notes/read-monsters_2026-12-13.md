# Readability lane read-monsters (`src/monsters/`), 2026-12-13

Tags: #readability #monsters #structs #armor

## Hand-off

Branch `claude/wk-read-monsters` from origin/main 79c58aaec8. Slice: `src/monsters/` and the
headers only it uses (`include/monsters/`). Other lanes own `src/scene/` and `src/bosses/`;
`include/bosses/boss_actor.h` is not edited here.

Status (2026-12-14): the shared-base finding is below and in `docs/subsystems/monsters.md`.
Fourteen families are done, each on its own branch (`claude/wk-read-monsters-<family>`), all
merged into `claude/wk-read-monsters`: armor, vorn, skeleton, axe, mummy, dog, centipede, golem,
ivy, lun, slime, ghost, octopus, spider. On the merged tree `nice -n 10 make -j4` ends
`build/boktai3.gba: OK` and `tools/test_all.py` passes. **No name was measured in the
emulator**: every name comes from reading code, tables and scripts (provisional where the
family notes say so). Not taken: Crow, Mimic (five Mimic routines sit at the end of
`dog.c`), Ghoul (+`ghoul_states.c`), Bee, Bat (+`bat_restore.c`), Sword (and the Sword code in
`src/monsters/ivy/`, see the Ivy note), and the fixed task monsters (cannons, statues, heads,
hands, Popbud, Ooze, pollen flowers). Next step for a successor: those families in that
order, one at a time, then the `FixedMonsterBase` proposal below.

Totals on the merged tree: readability (`--list src/monsters`) 559 hard / 534 minor -> 432 hard /
490 minor. Linter `src/monsters` 0 errors / 1,830 warnings -> 0 / 1,821; whole tree 3 errors /
5,016 -> 3 / 5,007. Two untaken families rose by renames elsewhere (Crow 13 -> 15 hard,
Bee 10 -> 12): the new enums let the census suggest names for their literals; not checked
further.

Merge fixes made here: `AXE_FLASH_PALETTE`'s comment read as a RAM symbol to
`tools/check_ram_literals.py` (fixed wording); the Ghost and Lun branches conflicted in
`lun.c` (Lun's version kept), `coverage/frontier.tsv` and `symbols/foundry_families.csv`
(each family's own rows kept); `lun.c` and `ghost.c` re-checked MATCH.

## Census and linter before

`python3 tools/readability.py --list src/monsters` on 79c58aaec8: 559 hard, 534 minor (the
list omits clean functions). By family (hard / minor):

| Family | Hard | Minor | Base |
|---|---|---|---|
| armor (`src/monsters/armor/`) | 71 | 90 | own task, `struct SceneCombatActor` |
| vorn | 53 | 27 | ChaseActor |
| skeleton | 49 | 30 | ChaseActor |
| axe | 37 | 41 | ChaseActor |
| mummy | 33 | 18 | ChaseActor |
| dog.c | 33 | 21 | ChaseActor |
| centipede | 32 | 29 | RoomActor (Tentacle) |
| golem | 25 | 20 | ChaseActor |
| ivy | 24 | 61 | ChaseActor |
| lun.c | 19 | 12 | RoomActor |
| slime.c, ghost.c | 18, 18 | 18, 21 | RoomActor |
| octopus.c | 17 | 13 | ChaseActor |
| spider.c, crow.c, mimic.c | 14, 13, 13 | 16, 15, 7 | |
| ghoul.c (+ghoul_states.c), bee.c | 11+4, 10 | 13+0, 13 | |
| sword | 8 | 18 | own task |
| fixed task monsters (wind 7, garmr 6, screamer 6, poison hand 5, plasma 5, statue 4, axe armor 4, vulcan 4, dragon puppy 4, muspell 3, popbud 3, ooze 0, pollen 0) | 51 | 44 | own template, see below |
| bat_restore.c, bat.c | 5, 1 | 1, 1 | RoomActor |

`python3 tools/concessions.py --summary`: whole tree 3 errors, 5,016 warnings; `src/monsters`
0 errors, 1,830 warnings (literal-local 421, literal-param 1,192, selector-param 30,
store-helper 51, field-address 82, single-use-predicate 46, const-local 8).

## The shared base: monsters do not open with BossActor

Measured with `tools/struct_views.py` (agbcc layouts) against `struct BossActor`
(`include/bosses/boss_actor.h`, 0x174 bytes) and checked against the creators and the shared
code. There are three monster bases, and none is BossActor or a prefix of it beyond the task
header.

1. **Registry monsters** (Skeleton, Vorn, Mummy, Dog, Golem, Mimic, Ghoul, Spider, Octopus, Ivy,
   Axe, Ghost, Bee, Crow, Slime, Lun, Bat, Tentacle): `struct RoomActor`
   (`include/link/session/room_actor.h`, 0x3D4) and `struct ChaseActor` (0x624). They are heap
   blocks linked into the scene-actor registry (`SceneActorRegistry_LinkActor`), not tasks: no
   `struct Task` at 0. RoomActor puts `object`/`drawable` at 0, a message receiver at 0x0C
   (BossActor: 0x118) and `struct SceneActorBody` at 0x50 (BossActor: 0x48). Not one byte of
   prefix is shared. No monster calls the boss code (`SceneActors_Register`,
   `SceneActors_Initialize`, `struct StateActor`: no hits in `src/monsters`). Already embedded in
   every class (docs/OBJECT_MODEL.md, family 2).
2. **Armor** (the elemental Armors, `src/monsters/armor/`): a task of 0x1134 bytes
   (`Armor_Create`, `Task_Create(8, ...)`), `struct SceneCombatActor`. It shares only `struct
   Task` (0x00-0x18) with BossActor; at 0x18 it has a `struct NavMeshRoute` and its
   `SceneActorBody` is at 0x3C, not 0x48. Its own class.
3. **Fixed task monsters** (turrets, statues, heads, hands; all `Task_Create(8, ...)`). They
   share a template of their own, not BossActor's (their body is at 0xC0):

   | Offset | Member | Type |
   |---|---|---|
   | 0x00 | task | `struct Task` |
   | 0x18 | age (frames alive; called age, timer or ticks) | u32 |
   | 0x1C | initialPosition | `struct ContactPosition` |
   | 0x24 | sprite | `DisplaySequenceSprite` / `ContactSwarmSprite` (0x2C) |
   | 0x50 | graphics | `struct ContactSwarmGraphics` (0x1C) |
   | 0x6C | collider | `struct ContactCollider` (0x54) |
   | 0xC0 | body | `struct SceneActorBody` (0x48, often still `u8 [0x48]`) |
   | 0x108 | update | the state function |
   | 0x10C | sequence | `struct DisplaySequenceState` (0x10) |
   | 0x11C | class members | health, damage, flash, HUD, scripts in a similar but not equal order |

   Exact in seven classes: AxeArmor, GarmrStatue, DragonPuppy, PoisonHand, Statue,
   OrangeSpineActor (plasma cannon), PinkSpineState (popbud). Variants: Ooze and PollenFlower have
   no `age` (everything 4 bytes earlier; PollenFlower also has no collider), Screamer has three
   colliders and MuspellHead two, VulcanCannon moves the body to 0x1C, and the wind cannon
   (`FanCannon`) is a pool slot with no task header (`age` at 0). **No function takes two of these
   classes as one type**: each class has its own copy of every routine (Create, InitFromScript,
   InitCollider, ApplyHitReaction, RecordDefeat, Destroy), and the shared calls take members
   (`SceneBody_Init(&p->body)`, `Anim_SetSequence(&p->sequence, ...)`,
   `PlayerCue_StepSequence(&p->sprite, &p->sequence)`). So the code proves a copied template, not
   a C base type. Proposal (not done): a `struct FixedMonsterBase` header for the 0x00-0x11C
   block of the seven exact classes; the variants keep their own layouts.

**What monsters share with BossActor, exactly:** bytes 0x00-0x18 (`struct Task`) for Armor and
the fixed task monsters; nothing for the registry monsters. Component types are shared
(`SceneActorBody`, `ContactCollider`, `SceneMessageReceiver`, `MotionTarget`) but at other
offsets, so no factoring of `boss_actor.h` is proposed.

## Families

Hard / minor from the merged tree's census (family filter of `--list src/monsters`):

| Family | Branch tip | Hard before -> after | Minor before -> after | Measured in emulator |
|---|---|---|---|---|
| armor | 9e326fd77d | 71 -> 26 | 90 -> 55 | no |
| vorn | d9bbeda4b2 | 53 -> 37 | 27 -> 23 | no |
| skeleton | 2cc28b1b8e | 49 -> 39 | 30 -> 26 | no |
| axe | 6abc997750 | 37 -> 24 | 41 -> 35 | no |
| mummy | 67515bd5c8 | 33 -> 24 | 18 -> 20 | no |
| dog | cf35af753d | 33 -> 33 | 21 -> 15 | no |
| centipede | fbeb1f3578 | 32 -> 26 | 29 -> 30 | no |
| golem | c692122888 | 25 -> 20 | 20 -> 19 | no |
| ivy (folder; Ivy's own code 13 -> 8) | 4835dbb704 | 24 -> 19 | 61 -> 65 | no |
| lun | fcdd662f62 | 19 -> 10 | 12 -> 17 | no |
| slime | 83df1a60fc | 18 -> 13 | 18 -> 19 | no |
| ghost | ac7b101d39 | 18 -> 15 | 21 -> 19 | no |
| octopus | d4331b1e9d | 17 -> 15 | 13 -> 14 | no |
| spider | cfa36e61b7 | 14 -> 11 | 16 -> 16 | no |

Minor rises are hard functions that dropped a class. Renamed functions also change which rows
the census lists (several families had functions under `SceneActor*` names before), so
before/after rows are not the same set of functions; the family notes below give their own
measurements. The per-family notes (renames, could not name, needs a change outside my slice,
for the Fable list) follow, as each sub-worker wrote them.

### Armor (read-monsters fork), branch claude/wk-read-monsters-armor

Tip 9e326fd77d, ten commits on be7c7cca2c. Every touched unit passes `tools/check.py`; all 99
Armor units were re-checked after the last code change (the last commit only edits comments).

#### Counts

| | before | after |
|---|---|---|
| census hard | 71 | 26 |
| census minor | 90 | 55 |
| census clean | 87 | 167 |
| linter (`concessions.py --summary src/monsters/armor include/monsters/armor`) | 0 errors, 108 warnings | 0 errors, 108 warnings |

Remaining reasons: placeholder-name 39, partial-type 34, goto 32, parked-constant 18,
steering 15, placeholder-field 13, offset-field 10, view-cast 9.

#### Structures

- `include/monsters/armor/armor_ai.h` (new): `enum ArmorKind`, `ArmorFlag`, `ArmorPace`,
  `ArmorGait`, `ArmorAction` (51), `ArmorBehavior` (46), `ARMOR_PHASE_DONE`.
- `SceneCombatActor`: `fieldB45` is `circleDelay`; the 0x1120 block is `union SceneCombatState`
  (`common`, `anchor` = the Bronze/Iron saved position, `full` = with `cycleTimer`); members
  renamed (step, mode, attackCooldown, secondaryCooldown, sequenceTimer, modeTimer, stepTimer).
  `SceneCombatActor_ResetAttackMode`/`ResetDefenseMode` still match with the union copies.
- Views folded into `SceneCombatActor`: everything in `armor_actions.c`, `armor_behavior.c`,
  `armor_tracking.c` (`ArmorActionController` and eleven private views gone). The "packed
  bitfield" player copy in the slam behaviors was a plain `struct ContactPosition`.
- `ArmorLaunchPart` filled (velocity, direction, return ticks, palette timer, target/start/
  delta/offset/scratch, callbacks, timer, turn/spin/stretch steps); `Motion0818Object`,
  `Motion0818Owner`, `SpinningApproachOwner` retired; fifteen part units folded.
  `enum ArmorPartAction` (stretch, orbit, spin, return, approach, flash, descent).
- Found while folding: `Armor_OnPartStateSound` compared the part's action with 6, which my enum
  pass had wrongly spelled `ARMOR_ACTION_SWING`; it is `ARMOR_PART_ACTION_DESCENT`.

#### Renames (symbols/functions.csv, pilot, portcov, coverage, docs/BUGS.md; `judged.py --check` clean)

Behaviors: `Armor_Behavior*` after `enum ArmorBehavior` (34 numbered names such as
`Armor_UpdateFacingAction6` -> `Armor_BehaviorFaceAndSwing`, plus `ActorController_RequestIdleAction`
-> `Armor_BehaviorIdle`, `Armor_UpdateDeathSequence` -> `Armor_BehaviorDefeat`, ...). Helpers:
`Armor_FaceAndRun`, `Armor_CirclePlayer`, `Armor_ChaseAlongAxes`; turns `Armor_StartSlowTurn`,
`Armor_StartFastTurn`, `Armor_StartFasterTurn`; `Armor_TriggerBehavior35` ->
`Armor_TrySidestepOnContact`. Decisions: `Armor_Decide<Kind>` for all sixteen kinds (unit files
renamed to match).

#### Could not name

- `SceneCombatActor.fieldB34` (only cleared).
- `ARMOR_FLAG_SPRITE_MODE` (0x400): sets AnimSprite flag 0x200, meaning unknown.
- ArmorLaunchPart `unknownFA`, the `unk_*` gaps at 0x04, 0x10, 0x24, 0xF0-0xFC, 0x10C, 0x120;
  ArmorLaunchGroup 0x5B4 (palette data pointer), 0x5BE, 0x5C0, 0x5C1.
- Per-kind meaning of `secondaryCooldown`/`modeTimer`/`stepTimer` beyond the comments.

#### Needs a change outside my slice

- `include/scene/collision/contact_collider.h`: `unknown3C` is the collider's base power; the
  Reset*Mode routines store the defense there.
- `include/engine/video/anim_sprite.h`: name AnimSprite flag 0x200.
- Bug candidates for docs/BUGS.md (unverified, need an emulator run):
  `Armor_BehaviorScriptedVisibility` decrements `behaviorCounter` while
  `Armor_DispatchBehaviorUpdate` increments it, so a nonzero delay from scene command 13 never
  ends; `Armor_DestroySpriteColliders` removes the part body colliders but not the attack
  colliders.

#### Left for the Fable list

- The twelve `Armor_Decide*` routines: private views (`ArmorSelection`, `ArmorDecisionActor`,
  `ArmorChaseActor`, `ArmorTimedActor`, `ArmorFacingActor`, `Armor`), raw offsets
  (`(u8 *)p + 0xb58`, `ArmorTargetPosition` cast) and goto ladders (32 gotos). The truthful model
  of 0x1120 is a per-kind union of decision structs.
- `ActorController_UpdateLayeredMid`/`NoSound`/`LayeredEnd`: `*(u16 *)(s - 14)` from the phase
  pointer and raw `0xb20`/`0xb22`/`0xb32` stores; the plain member form does not match (register
  reuse of the phase value) - real steering, left visible.
- `Armor_ApplySceneCommands` takes `u8 *` with raw offsets and the `SETF` selector-style macro.
- The attack collider at part+0x48 should be `struct ContactCollider attackCollider`;
  `Armor_UpdatePartFlash` copies its x,y,z as a `PackedContactVector`, which blocks the fold.
  `ArmorLaunchState`/`ArmorLaunchPositionSlot` are views at part+0x119 / part+0 used by
  `Armor_QueueFallingParts` and the group helpers.
- Still-private part views: `Armor_InitParts` (ArmorInit*), `Armor_UpdatePart`,
  `Armor_OnPartDamageCollision`, `Armor_UpdatePartColliders`, `SceneEffectPool_Update`,
  `armor_motion.c` (seven walk/turn views), `Armor_UpdateBehaviorAfterContact`,
  `Armor_UpdateContactBoost`, `Armor_UpdateAccumulatedBehavior`, `Armor_TrySidestepOnContact`.
- `scene_combat_actor.c` Reset*Mode: inline `SetAttackCategories` steering locals.

### Vorn: lane note (read-monsters, branch claude/wk-read-monsters-vorn)

#### Numbers (src/monsters/vorn)

| | before | after |
|---|---|---|
| readability hard | 53 | 36 |
| readability minor | 27 | 25 |
| linter (src + include/monsters/vorn) | 0 errors, 196 warnings | 0 errors, 196 warnings |

All 7 units pass `tools/check.py`, and `tools/portcov/judged.py --check` passes. No ROM make
was run; the parent runs it.

#### Commits

* 05a77e5028: member names (stolen item, flee, evade, retreat, grab, last-actor script) and
  `enum VornRunFlag`.
* e8c75788a6:
  * Run flags by name.
  * The `SceneActorAnimationLink` view of Vorn is gone from the vorn files:
    `phaseTimer` = `maximumDistance`, `flags` = `runFlags`, `phaseDuration` = `grabCooldown`.
  * The `+0x6D4` raw offsets are gone.
* 7cbce94df0: 40 function renames. They are carried into `symbols/functions.csv` (with notes,
  confidence low), `docs/BUGS.md` D33, the pilot segment and tactics files, the portcov
  outcome tests, `gcl/names/vectors.csv`, `tools/testbench/catalog.json` and
  `symbols/foundry_families.csv`.
* 1a693d1007:
  * `enum VornAction` (behavior indices 2, 7, 15–24) and `enum VornItem`.
  * Collider callback signatures `(ContactCollider *, ContactCollider *, actor)`.
  * Local names.
* d9bbeda4b2: `ROOM_ACTOR_STATUS_INTERACTING`, and `VORN_ACTION_RUN_ROUTE` at the last
  literal site.

#### Renames (main ones)

Grab and theft:
* `Vorn_OnScriptActionRequest` → `Vorn_OnGrabContact`
* `SceneActor_TryLaunchSelectedItem` / `SceneActor_TryLaunchItem13` → `Vorn_StealRandomItem` / `Vorn_StealSolarFruit`
* `Vorn_BeginAction16` → `Vorn_BeginGrab`
* `SceneActorPhase_UpdateCooldown` → `Vorn_UpdateGrab`
* `SceneActor_UpdateTargetedAttack` → `Vorn_UpdateGrabSwing`

Eating:
* `Vorn_UpdateScriptedAnimation` → `Vorn_UpdateEating`
* `SceneActor_RunPositionScript` → `Vorn_EatStolenItem`

Running:
* `Vorn_BeginResponsePursuit` → `Vorn_BeginFleeWithItem`
* `Vorn_BeginPursuitRoute` → `Vorn_BeginEvade`
* Actions 15–24 → `Vorn_UpdateRunRoute`, `Vorn_UpdateRunTurn`, `Vorn_UpdateRestAnimation`, `Vorn_UpdateSideStepEnd`, `Vorn_UpdateUphillRun`/`Turn`, `Vorn_UpdateRetreatRun`/`Turn`, `Vorn_UpdateFaceAfterRetreat`, `Vorn_UpdateAfterEating`

Last-actor script:
* `SceneActor_TrySoloAction` / `SceneActorReaction_UpdateFacingAttack` / `Vorn_RunPendingScript` → `Vorn_TryLastActorScript` / `Vorn_UpdateLastActorScript` / `Vorn_RunLastActorScript`

The full list with notes is in `symbols/functions.csv`.

Members: 27 renamed; `field6D6` and `vector6E0` stay as they are.

#### Could not name

* `field6D6` and `vector6E0`: only cleared, in `SceneActor_ResetContextAnimation`.
* The `unknown*` pads at 0x68E, 0x6A0, 0x6C2, 0x6D2, 0x6EA and 0x6EE: no reader.
* `SceneActorRegistryRoute`: opens with unknown bytes.
* `pad` in the destination: these are shared types.

#### Needs a change outside my slice

* Three names left as they are, because other units declare them:
  * `SceneActor_IsFacingNearbyTarget` (meaning `Vorn_CanGrab`) and
    `SceneActorPhase_SelectLinkedAnimation` (meaning `Vorn_UpdateRetreatWatch`) are declared
    in `src/monsters/spider.c` and `src/scene/actor/behavior/SceneActorControl_UpdateRouteApproach.c`.
  * `SceneActor_DispatchContextAction` (meaning `Vorn_ResumeRunMode`) is declared and called in
    `src/monsters/skeleton/skeleton_main.c`.
  * Rename them together with those owners.
* `include/npc/manager/scene_actor_animation.h`: `SceneActorAnimationLink` describes Vorn
  bytes (0x6CC, 0x6D4, 0x6E8). Its remaining users outside Vorn should be checked.
* `tools/scope/README.md:1330` names three old Vorn functions in a history paragraph. Left as
  it is.

#### For the Fable list

* Parked-constant literal-locals: 57 literal-local warnings and 122 literal-param warnings.
  They are concentrated in `Vorn_UpdateSideStepEnd`, `Vorn_UpdateGrab`,
  `Vorn_BeginFleeWithItem` and `Vorn_ResumeRouteAfterReaction`.
* The `ChaseFlags40`, `VornResponseFlags` and `VornRetreatFlags` bitfield views of `runFlags`
  are steering for the match.
* `Vorn_StealRandomItem` and `Vorn_StealSolarFruit` keep a second pointer to the Vorn
  (`thief`). Without it, allocation changes.
* `Chase_SetState_1` (vorn_ai.h) is a numbered helper with one use.

### Skeleton: read-monsters fork note (2026-12-13)

Branch `claude/wk-read-monsters-skeleton` (from `claude/wk-read-monsters`), tip 2cc28b1b8e.
Commits: f4d9e6d93f, ef66fe1ff2, b207a1395c, 623d9a262c, 2cc28b1b8e. Every unit passes
`tools/check.py`, and `tools/portcov/judged.py --check` passes.

#### Census and linter

| | before | after |
|---|---|---|
| readability hard / minor / clean (94 functions) | 49 / 30 / 15 | 38 / 28 / 28 |
| concessions (skeleton src + include) | 0 errors, 188 warnings | 0 errors, 186 warnings |

Census caveat: the new `enum SkeletonBehavior` makes readability.py report
`magic-number 0 -> SKELETON_BEHAVIOR_CONTACT_ATTACK` on SetState calls, where 0 is a behavior
index of another phase. These are false positives. I left the literals alone rather than
mislabel them.

#### Structure

- Deleted `include/monsters/skeleton/scene_actor_timed_behavior.h`, an unused private view that
  also held `SceneActorFacingTarget`.
- Skeleton_CanEvadeTarget now reads the player's facing through `struct SceneActorBody`, the
  real type of `tracking.target`.
- Fields renamed and commented:
  - stationaryPursuitCooldown, lungeSpeed
  - contactAttackCooldown, windupAttackCooldown, multiHitAttackCooldown, unsetAttackCooldown
  - attackCooldownFrames[4], attackRestFrames, downedOption
- New enums and defines:
  - `enum SkeletonBehavior`
  - SKELETON_ACTION_START_DOWNED, SKELETON_ACTION_PREFER_CONTACT, SKELETON_ACTION_PROBE_APPROACH
  - SKELETON_PROFILE_DOWNED
  - SKELETON_CONTROL_DOWNED_WAIT (0x39), SKELETON_CONTROL_KNOCKED_FLIGHT (0x3D)
- The skeleton files now use named constants from elsewhere:
  - scene_actor_gate.h's SCENE_ACTOR_MOTION_GATE_CONTROL and SCENE_ACTOR_GATE_PENDING
  - CONTACT_COLLIDER_DISABLED
  - every SelectDirectionalEntry slot as a SKELETON_PROFILE_ name
  - `MONSTER_CATEGORY_*` names for the categories
  - character literals for the keywords

#### Renames (symbols/functions.csv; carried into docs/BUGS.md, tools/pilot, tools/portcov, gcl/names, coverage/)

RestartBehavior57→Skeleton_ReviveFromScript, BeginTimedBehavior56→Skeleton_BeginEvasiveHop,
TryBeginNearbyBehavior16→Skeleton_TryBeginContactAttack, RunCategoryAction→Skeleton_RunContactAttack,
RunTimedAction→Skeleton_RunWindupAttack, RunAlternateTimedAction→Skeleton_RunMultiHitAttack,
CaptureTargetAndRunAction→Skeleton_RunHomingBurst, ApplyThreshold→Skeleton_RestAfterAttack,
ReadPParameters→Skeleton_ReadAttackCooldowns, ParseOptions→Skeleton_ReadDefeatOptions,
Actor_RestoreSnapshot→Skeleton_RestoreAfterHurt, UpdateRange→Skeleton_HoldRangeUntilAttackReady,
TickContactAnimation→Skeleton_TickContactAttack, TickQueuedContact→Skeleton_TickArmedContactAttack,
TickForwardBurst→Skeleton_TickWindupLunge, TickMultiHitAnimation→Skeleton_TickMultiHitAttack,
TickHiddenTimeout→Skeleton_UpdateDownedWait, TickHiddenResponse→Skeleton_UpdateVisibilityAndCooldowns,
TrySink/SinkThenDefeat/ReturnToRouteEntry/FindOpenNeighborDirection/UpdateProfileForCategory→Skeleton_ same,
UpdateGate→Skeleton_UpdateReactionGate, SelectBehaviorByTargetAngle→Skeleton_SelectAttackByTargetAngle,
InitBehaviorColliders→Skeleton_InitColliders, CanTurnTowardTarget→Skeleton_CanEvadeTarget,
TryStartContact→Skeleton_TryEvadeOnContact, SelectTileParameter→Skeleton_GetStepSpeed,
SetProfileEntries→Skeleton_SelectStanceAnimations, ReadCallScriptConfig→Skeleton_ReadCallScript,
TriggerCallOnCount→Skeleton_CountHitForCallScript, SceneActor_TryForward→Skeleton_ForwardColliderContact,
ResolvePendingObjectSkeleton→Skeleton_ResolveSpottedTarget, IsFlag512Set→Skeleton_IsProbeApproaching.
I also renamed placeholder locals in about a dozen functions (s/a/b/m/p_/tmp → actor, scriptId,
limit, motionMask, ...).

#### Could not name

- `downedOption`: no reader in the family.
- `unsetAttackCooldown`: no attack reads it.
- Motion flags 0x800 / 0x1800 / 0x2000 / 0x4000.
- Control kinds 13, 16, 0x38.
- Pads 0x6DA, 0x6EC, 0x700, 0x74A.
- Equipment-drop sprite sequences 0 and 4. Naming them via an enum argument changed codegen
  (the select of `category == ARMED ? 4 : 0` is in the ROM), so they stay as written.
- Skeleton_HandleVisibilityRequest's `Skeleton_TestActionFlags(..., &actions)` helper. The plain
  `state->actionFlags & ...` form does not match (the address is CSEd differently).

#### Needs a change outside my slice

- `include/scene/actor/scene_actor_script.h`: the SceneActorScript view duplicates Skeleton
  offsets (parameter702 and others). It should go, with callers using `struct Skeleton`.
- `SceneActorChaseTarget` (playerIndex at byte 8) and `SceneActorBody` (mode/direction) describe
  the same player object. Scene should fold them.
- SceneActorReaction_IsRangeReady is Skeleton logic but is also called by dog.c and ghoul.c, so
  it keeps its SceneActor name. It needs a shared or per-family decision.
- Most of the remaining hard weight is `parked-constant via SceneActorChase_SetControl` (a scene
  header inline) and the SceneActorChasePlayer raw-offset in scene helpers.
- Shared names wanted in scene headers for motion flags 0x800/0x1800/0x2000/0x4000 and the
  generic control kinds.

#### For the Fable list

- Skeleton_HandleVisibilityRequest: find the plain-field form that matches.
- Skeleton_Init and Skeleton_ReactToContact: view casts into SceneActorAnimationTileDrawable and
  SceneActorChasePlayer remain.
- readability.py: scope the magic-number suggestion to the enum of the callee parameter. Today it
  suggests any enum with that value.

### read-monsters: Axe (branch claude/wk-read-monsters-axe)

Commits, oldest first, all pushed:
1cfa83c10b (struct), 74bf158b17 (enums and 39 renames), 0cf65d1bd3 (locals and home route),
5df9d0b354 (player view), 6abc997750 ('P').
All three units pass `tools/check.py`, and `tools/portcov/judged.py --check` is OK.

#### Census (`tools/readability.py --list src/monsters/axe`)

| | before | after |
|---|---|---|
| hard / minor functions | 35 / 41 | 23 / 34 |
| placeholder-name | 37 | 0 |
| offset-field | 34 | 0 |
| partial-type | 7 | 2 |
| magic-number | 17 | 6 |
| placeholder-field | 6 | 2 |
| raw-offset | 8 | 7 |
| view-cast | 23 | 31 |
| parked-constant | 52 | 58 |

`view-cast` and `parked-constant` went up because private views became casts of the
`void *drawable` to shared drawable types, and literal locals now carry enum names. Neither
counts more steering.

Linter (`tools/concessions.py --summary`): 0 errors before and after; warnings went from
98 to 94 (field-address 6 → 2).

#### Structure

- `struct Axe` now has a single layout. New members: `paletteTransition`, `flashPalette`, the
  `flash*` timer, level and requests, `routeSpeed`/`routePoints[9]`/`routePointIndex`,
  `driftMotion`, `twinSplitFrames`, `easeFrames`, `shakeStrength`, and the `twin*`/`orbit*`
  members.
- The private views are gone: AxeFlashState, S080FB4EC_*, AxePaletteContext, AxeRoute,
  DampedMotionState, AxeTrailSprite, AxeFadeSprite, S080FA7D0/E (now `group.homeRoute`)
  and AxeLungePlayer (now `struct Player`).
- New enums: AxeFlag, AxeTwinFlag, AxeBehavior and AxeAction, plus AXE_RED_TRAIL_PALETTE
  and AXE_FLASH_PALETTE.

#### Renames (`symbols/functions.csv`; also coverage, BUGS, pilot, portcov, testbench)

- **Attacks:** Axe_Run/End{Spin,Slam,Lunge,Throw}Attack, Axe_RunTwinAttack.
- **Twin:** Axe_UpdateTwin{Split,Appear,Orbit,SpinAway,Flash,BlinkOut}, Axe_OnTwinBodyContact.
- **Vanish chain:** Axe_UpdateVanish, Axe_WaitToRelocate, Axe_PickRelocationPoint, Axe_UpdateReappear.
- **Effects and helpers:** Axe_UpdateAttackFlash, Axe_UpdatePulseFlash, Axe_SetTrailPalette, Axe_BindTrailPalette, Axe_SetTwinPalette, Axe_TickTrailLifetimes, Axe_RemoveTrailSprites, Axe_RemoveTwin, Axe_SetTwinPosition, Axe_UpdateTwinColliders, Axe_InitTrailColliders, Axe_InitTrailSprites, Axe_ReadScriptOptions, Axe_AdvanceReactionCount.
- **Prefix only (SceneActorControl_ → Axe_):** {Settle,Tilt,Recover,Finish,Reset}Rotation, Hover, Drift, UpdateHoverHeight, InitHoverState, CanAdvanceHover.

#### Could not name

- unknownA37, unknownC90, unknownCA2, unknownCAA, unknownE42, unknownE50, unknownEA5, unknownECC and unknownEB3.
- Who writes `routePoints`.
- The rotation chain's exact motions, so those got the prefix only.

#### Needs a change outside my slice

- `actor->base.drawable` is `void *`. A typed drawable union in RoomActor would remove the 31 view-casts.
- The state numbers 1 and 3 need a shared registry-state enum.
- `Path_GetPointData` is declared locally as `u8 *(u8 *)`, which conflicts with `scene/terrain/path.h`.
- The base flag bits (motionFlags 0x100, placementFlags 0x1800, statusFlags 0x100000) need shared names.

#### For the Fable list

- `Axe_PickRelocationPoint`: bitfield and raw-offset delta arithmetic on `RouteSelectionPosition`.
- `Axe_UpdatePaletteTransition`: field-address helpers.
- The `AxePlayer` struct copy in the route followers.
- `(&x->colliderB)->flags |= …`: the plain `x->colliderB.flags` spelling mismatches in all three units (it changes scheduling).
- `AxeFlags16` in `Axe_UpdateCollapsePhase`.

### Mummy fork note (branch claude/wk-read-monsters-mummy, tip 67515bd5c8)

#### Before / after

| Measure | Before (be7c7cca2c) | After (67515bd5c8) |
|---|---|---|
| readability.py --list src/monsters/mummy: hard | 33 | 24 |
| readability.py --list src/monsters/mummy: minor | 18 | 20 (hard functions fell to minor) |
| concessions.py --summary mummy src + header | 0 errors, 167 warnings | 0 errors, 167 warnings (unchanged) |

All three units are byte-exact under `tools/check.py`. `tools/portcov/judged.py --check` is clean.

#### Commits

1. 9950f92c41: member names (maxBombSpeed, bombFuse, bombCooldown, straightRouteCooldown,
   bombDodgeCooldown, bombWait, leapDistance, initialTracking*) and `enum MummyFlag`.
2. 7f3ffd2b33: function renames, `enum MummyAnimationSlot`, `enum MummyAction` and
   `enum MummyControlKind`, applied to every SelectDirectionalEntry, SetBehavior and controlKind literal.
3. 67515bd5c8: local and parameter names, doc comments from the new evidence, and
   StoreHalf/StoreSpeed renamed to Mummy_SetPaletteTimer.

Structure: `struct Mummy` already embedded `struct ChaseActor chase` and had one layout. The
MummyCheckpointContext view is gone.

#### Renames (symbols/functions.csv, foundry_families.csv, coverage/*.tsv)

| Old name | New name |
|---|---|
| Mummy_FireAcceleratingVolley | Mummy_ThrowBombVolley |
| SceneActor_UpdateAnimationCheckpoint | Mummy_UpdateBombThrow |
| Mummy_ResumeRouteAfterCheckpoint | Mummy_RunBombThrow |
| Mummy_ResumePlayerPursuit | Mummy_RunLeapAttack |
| SceneActor_UpdateDirectionalAnimation | Mummy_UpdateLeap |
| Mummy_EnterIdleControl | Mummy_SelectAttack |
| Mummy_CanPassMovementThreshold | Mummy_IsAttackReady |
| Mummy_UpdateMovementTimers | Mummy_CountDownBombTimers |
| Mummy_UpdateMovementCooldown | Mummy_CountDownStraightRouteCooldown |
| Mummy_UpdateTemporaryFlagTimer | Mummy_UpdateInteractionTimer |
| Mummy_ClearInactiveActionFlags | Mummy_ClearRouteFlagsOutsidePlayerRoute |
| BouncingObject_RefreshNearbyHeading | Mummy_TryDodgeBomb |
| SceneActor_StartAdjacentCellRoute | Mummy_StepAwayFromBomb |
| SceneActor_FindDirectionalCell | Mummy_FindOpenNeighborCell |
| SceneActor_TryTrackNearbyPlayer | Mummy_TryTargetPlayerOnWall |
| SceneActorPath_FaceAndCheckStraightPath | Mummy_FaceAndCheckStraightPath |
| Mummy_IsPlayerFlag8Set | Mummy_IsPlayerAgainstWall |
| SceneActor_EnterMotionPhase | Mummy_ReactToTarget |
| SceneActor_WaitForControlCompletion, then Mummy_WaitForEntryControl | Mummy_TurnOnPlayerRoute |
| SceneActorAnimation_UpdateDirectionalEntry | Mummy_UpdateFindPause (low confidence) |
| Mummy_UpdateScriptedAction | Mummy_ReactToFoundTarget |
| Mummy_UpdateDelayedPursuit | Mummy_WaitAfterLosingTarget |
| Mummy_InitActionHandlers | Mummy_SetAlertTable |
| Mummy_SetControlPreset | Mummy_SetActionTable |
| SceneEffect_EmitPositionPattern | Mummy_SpawnDefeatExplosions |
| Mummy_UpdateBehavior | Mummy_UpdateFrameTimers |
| Mummy_UpdateSpecialFlags | Mummy_UpdateAfterControl |
| Mummy_UpdateDescriptorPursuit | Mummy_FollowPlayerRoute |
| Mummy_UpdatePlayerRouteTransition | Mummy_StandOnPlayerRoute |
| Mummy_UpdateDying | Mummy_UpdateDowned |

#### Could not name

- unknown624[0xA8], unknown6E0[8], counter6EE (only cleared), initialTrackingRange and
  initialTrackingX (written once, never read here).
- Player status bit 0x200 in Mummy_OnAttackCollision, which queues a one-point self-hit.
- Player status bit 8 is named "against a wall" (Mummy_IsPlayerAgainstWall) with low confidence.
- Shared action slots 0, 1, 3, 4, 9 and 10 have no enum names because the Mummy never names them.

#### Needs a change outside my slice

- Shared headers still feed the hard census: `SceneActorChasePlayer` pads to its member, which shows
  as raw-offset via SceneActorChase_Arrive in 7 functions. Placeholder fields `pad`, `field14`,
  `field5C6` and `field43C` live in scene headers. `SceneActorPlacement_ResetStateThree` is a numbered name.
  Fixing these needs edits in `include/scene/...`, which belongs to another lane.
- `vorn.h`: no change was needed.

#### For the Fable list

- Mummy_OnAttackCollision: reading `colliderA.responseValue` plainly costs 10 instructions of
  register allocation. The address arithmetic in Mummy_ResponseAddress is steering and is commented
  as such. The function stays hard.
- The 167 linter warnings (literal-param 133, literal-local 25) are the shared chase inline copies
  ("This class's own copies…"). They need the shared-inline rework, not Mummy-local work.
- Mummy_TryEngageTarget and Mummy_TryTargetPlayerOnWall still use goto (5 and 2) and view-casts.

### Dog (read-monsters fork) — note

Branch `claude/wk-read-monsters-dog` from 3c142be801, tip cf35af753d (pushed).
Commits: 959222650f (enums, 32 function and 12 member renames, references), 277a02bc54
(use the names; real locals), 722f8f81c4 (mark the Mimic tail), cf35af753d (drop the
hit-response offset helper). `tools/check.py src/monsters/dog.c` and `mimic.c`: MATCH.
`tools/portcov/judged.py --check`: clean.

#### Census
| | before | after |
|---|---|---|
| readability hard / minor / clean | 34 / 20 / 19 | 33 / 15 / 25 |
| concessions errors / warnings | 0 / 125 | 0 / 125 |

#### Renames
Functions (symbols/functions.csv, foundry_families.csv, coverage/*.tsv, docs/BUGS.md,
gcl/names/proc.csv, tools/portcov/cutscene_steps.py): Dog_UpdateItemDrop→Dog_GetStepSpeed,
SelectAnimationOne/Zero→PlayWalk/PlayStandAnimation, AnimationSixteen/FourteenReaction→
UpdateLeapLanding/UpdateRun, OnReactionCleanup→OnHidden, DefeatDelay/Finish→Downed/GetUp,
ProbeApproach→RunRetreat, ActionPhase→TurnThenRetreat, EntryRecovery→TurnTowardTarget,
ResumeRoute→RouteToMarkedPosition, ChasePlayer→RushPlayer, TrailAttack→UpdateBreathAttack,
IsActionTimerExpired→IsAttackReady, ArrivalAnimation→UpdateAlertPose, three Set*Preset→Install*Table,
ScriptedAction/DelayedPursuit→ReactToFoundTarget/WaitAfterLosingTarget, and 13 SceneActor*
names used only by the Dog → Dog_* (TickRushTimer, RunDropScript, InitColliders,
SpawnBreathMote, UpdateBreathCharge/Blast, WaitUntilAttackReady, UpdateRetreatRun,
UpdateDefeat/DefeatBlink, RefreshProfile, SelectRunProfile, TickAttackCooldowns, TickTurnDelay).
Members: near/far/leap range → leapAttack/breath/rushLeap RangeSquared; actionTimer/Delay/
alternateActionDelay → rushTimer/rushInterval/rushIntervalChasing; near/farTimer →
leap/breathCooldown; near/farDistance → leap/breathCooldownFrames.
Enums: DogVariant, DogFlag, DogAction, DogBehavior, DogAnimationSlot, DogControlKind.

#### Could not name
unknown6AA; Dog_OnSecondaryReactionCleanup, Dog_OnAuxiliaryUpdate (kept); the 0x75/0x82/0x87
response line numbers; the shared control kinds (0x10, 0x1A, 2, ...).

#### Needs a change outside my slice
* DogApproachContext and `SceneActor_StartFlaggedAnimationPhase(struct Dog *)` are the Mimic
  (originCell 0x658, reactionFlags 0x65C). Folding into `struct Mimic` fails: including
  mimic.h conflicts with dog.c's local prototypes (SceneActorCollision_InitBody/InitAttack,
  SceneActorReaction_HandleColliderContact, ...). Fix: give those shared functions one
  prototype in a scene header, then include mimic.h and drop the view; rename mimic.c line 91.
* No shared enum for the chase control kinds; the remaining parked-constant warnings come
  through SceneActorChase_SetControl and other scene inlines.

#### For the Fable list
* Remaining raw offsets: `SetTurnClockwise` (offsetof write; a plain field store gains 56
  bytes), `GroupRoute` (plain `group->route` gains 64 bytes), `(struct EngineMap **)0x030052F4`,
  the `*(u32 *)&state & 0xFFFFFF == 0xC0000` test.
* readability hard 33: mostly parked-constant via shared inlines and the Mimic tail.

### Centipede / Tentacle: lane note (read-monsters, branch claude/wk-read-monsters-centipede)

#### Numbers (src/monsters/centipede)

| | before | after |
|---|---|---|
| readability hard | 32 | 24 |
| readability minor | 29 | 31 |
| linter (src + include/monsters/centipede) | 0 errors, 128 warnings | 0 errors, 128 warnings |

Every centipede unit, `src/monsters/vorn/Centipede_SetSegmentPosition.c` and
`src/monsters/slime.c` pass `tools/check.py`. `tools/portcov/judged.py --check` passes.
No ROM make was run.

#### Structure

* `struct TentacleAnimationSegment` opens with `DisplaySequenceSprite sprite` +
  `SpriteRenderResource graphics` (AnimData_Load / Sprite_Init targets). 0x109 = `wavePhase`,
  0x10A = `swayAngle`.
* Folded into TentacleBody / RoomActor: TentacleBodyAnimationView, the wave views, the
  Group/Segment/Actor views of Centipede_UpdateSegmentPositions, Init's TentacleActor (0x8D0 =
  `attackFlags`, 0x8E6 = `releaseFrame`), UpdateSegmentColliders' TentacleActor and its
  0xB4 byte walker (now `attacks.first/second/flags/parameter[slot]`), the ActorTrail and
  TrailOscillator views, SavedPair, TentacleWanderState, ActorReactionContext and the Q/R
  views of Centipede_OnResolveVariantValue (now the drawable's sequence index/elapsed).
* Members named: `trailShiftPeriod` (0x874), `pulseSoundDelay` (0x8F4), `remainingSegments`
  (was `spreadStage`).

#### Renames (symbols/functions.csv, foundry_families.csv, coverage ledger/trace/frontier)

SpritePool_FlagEntries → Centipede_HideRemovedSegments; SpritePool_ConsumeStateFlag →
Centipede_ReleaseMarkedSegmentBody; SceneActor_ResetQueuedState → Centipede_EnterReactionIdle;
SceneActor_TryRequestFacingReaction → Centipede_TrySpotFacedTarget;
SceneActorPlacement_UpdateFlaggedResponse → CentipedeBody_UpdateSpreadWander;
ActorTrail_RemoveAllSegments / RemoveLastSegment / ResetAtSavedPosition / UpdateTimedScale /
ApplyAngularOffsets / RestoreSavedState → Centipede_RemoveAllSegments / RemoveLastSegment /
ResetAtSavedPosition / UpdateRecoveryPace / SwaySegments / UpdateReappear;
Tentacle_FireSecondaryAttack → Centipede_UpdateHeadAttack. Unit files renamed to match.

#### Could not name

TentacleBody 0x876[2], 0x8D5, 0x8DC[8], 0x8F6[2], 0x90C[0x18]; CentipedeRoute 0..0xB;
segment 0x10B[9]; `spin`; status bit 0x10000 (set by the animation query).

#### Steering kept (tried, recorded)

* Centipede_UpdateSegmentColliders: one byte pointer per member, two spellings of the attack
  collider; a plain `segments[index]` loop does not match (comment in the file).
* Centipede_UpdateSegmentPositions: the `Centipede_SegmentHasStatus` u8 predicate and the
  original walk; a full rewrite differs (ROM keeps pointers to status and the segment).
* Centipede_OnResolveVariantValue: `u32 stepped = 0x10000` local (the plain `|= 0x10000`
  mismatches).

#### Needs a change outside my slice

* `src/monsters/vorn/Centipede_SetSegmentPosition.c` (vorn dir, centipede function) now
  takes `struct TentacleBody *` and includes centipede_body.h; it belongs in
  src/monsters/centipede.
* Centipede_Init still writes the head sprite position as `drawable + 0x1C` / `+ 0x40`
  (shared MonsterInit drawable kinds; needs a typed drawable union in shared headers).
* `PROGRESS.json` still names the old functions (regenerated at integration).

### Golem (read-monsters wave 2) — branch claude/wk-read-monsters-golem, tip c692122888

#### Numbers
| | before | after |
|---|---|---|
| readability hard / minor (`tools/readability.py --list src/monsters/golem`) | 25 / 20 | 20 / 18 |
| linter (`concessions.py --summary src/monsters/golem include/monsters/golem`) | 0 errors / 129 warnings | 0 / 129 |

All three golem units and `src/monsters/skeleton/skeleton.c` pass `tools/check.py`.
`tools/portcov/judged.py --check` passes. No ROM build run.

#### Structure
- `GolemChargeContext` / `GolemChargeState` (view at 0x680 with u16 0x680) deleted; one
  layout in `struct Golem` (s16 `stamina` is the truthful type: it is compared `<= 0`).
- `SceneActorRouteContext` (scene header) is no longer used by Golem: its `destination` at
  0x694 is `Golem.targetDestination`. The view in `include/scene/motion/scene_actor_route.h`
  now has no users in src/monsters (left in place: outside my slice).
- `Unk080C47DCObject` / `Unk080C47DCLink` removed: they were `chase.group.route` and the
  route probe's `destination`. `Golem_AlignRollTarget` now takes `struct Golem *`.
- Raw-offset `Flag(actor, mask, 0x2D4)` replaced by `SceneActorChase_QueryMotionFlags`.
- `GolemCombatResetContext` (named in OBJECT_MODEL.md) was already gone on this base.

#### Renames (functions.csv, coverage, BUGS.md, scope README carried)
Skeleton_TryTriggerAction→Golem_TrackTargetDestination, Skeleton_ClearPendingFlag→Golem_ClearDestinationFlag,
SceneActorRoute_CommitReachableDestination→Golem_StoreTargetDestination, SceneActorRoute_SetReachableDestination→Golem_SetReachableDestination,
Golem_ReturnHome→Golem_BeginRoll, Golem_UpdateChargePursuit→Golem_Roll, Golem_ChargeOrApproach→Golem_DashOrRoll,
Golem_ResumeRouteAfterControl→Golem_EndRoll, Golem_UpdateHoldTimer→Golem_WaitDashWindup, Golem_BeginSlideState→Golem_RunDash,
Golem_UpdateChargeSettle→Golem_WindUpThenRoll, Golem_ChargeOrReturnHome→Golem_DashOrRecenter, Golem_UpdateSettle→Golem_RecoilThenRoll,
Golem_Begin/UpdateChargeBuildup→Golem_Begin/UpdateRollWindup, Golem_UpdateChargeWindup→Golem_UpdateDashWindup,
Golem_UpdateRouteMotion→Golem_UpdateRolling, Golem_UpdateChargeStop→Golem_UpdateRollStop, Golem_UpdateChargeRecovery→Golem_UpdateTurnStop,
SceneActorReaction_SlideBack→Golem_UpdateSlideToStop, Golem_UpdateSlideImpact→Golem_UpdateDash, Golem_AlignChargeTarget→Golem_AlignRollTarget,
SceneActor_AccelerateForTerrain→Golem_AccelerateForTerrain, SceneActorControl_RefreshMotionRoute→Golem_RefreshMotionRoute,
Skeleton_LookupAnimationEntry→Golem_GetAnimationSound, Skeleton_ClearDirectionalEntryFlag→Golem_HoldWindupPose.
Members: stopSoundPending, countdown, golemFlags, initialRange, dashHitId, stamina, speed, settleSpeed,
pursuitFrames, dashMeter, windupFrames, facingQuadrant, stopPhase, rollHeading, settleFrames,
previousHeading, slideDirection, targetDestination, rollTarget. Enums GolemFlag, GolemBehavior, GolemAnimation.
skeleton.c follows `direction68E`→`rollHeading`.

#### Could not name
countdown's setter (none in Golem code), field67C, unknown692, field693, gaps 0x630/0x636/0x664/0x674/0x6A4;
initialRange and pursuitFrames are write-only. Behaviors 6-9 transitions are from a read, not an emulator trace.

#### Needs a change outside my slice
- `SceneActorRouteContext` in scene_actor_route.h may now be unused; remove if no other user.
- readability flags `magic-number 0x80 -> SCENE_ACTOR_MOTION_GATE_CONTROL` and SceneActorChasePlayer
  raw-offset pads via shared chase inlines (`SceneActorChase_Arrive*`, `Golem_ArriveAfterDelay`) — those
  live in shared scene headers.
- readability's `magic-number 7/0 -> GOLEM_BEHAVIOR_*` hints are false positives (phase 0 / state 3 calls).

#### For the Fable list
- Remaining hard: Golem_UpdateHitReaction (SceneActorChasePlayer view casts), Golem_Roll and
  Golem_DashOrRecenter (gotos), Golem_UpdateSlideToStop (drawable view casts, gotos),
  Golem_Init (field-address steering, numbered callee), `parked-constant literal-local` via
  SceneActorChase_SetControl across ~12 functions.
- `Golem_AlignRollTarget` still matches only with both `*route` and `group->route` spellings and a
  `u8 *heading` pointer; a single spelling moved registers.

### Ivy worker note

Branch `claude/wk-read-monsters-ivy`, base 2cd99d83b9, tip 4835dbb704 (3 commits).
`tools/check.py src/monsters/ivy/ivy.c`: MATCH (both segments). `judged.py --check`: clean.

#### Census (`tools/readability.py --list src/monsters/ivy`)

| | before | after |
|---|---|---|
| whole directory, hard | 24 | 19 |
| whole directory, minor | 61 | 65 |
| Ivy proper (< 080F1C08), hard | 13 | 8 |
| Ivy proper, minor | 14 | 18 |

Hard → minor moves come from the IvyDrawable view and the placeholder handler names going away.
Linter (`concessions.py --summary src/monsters/ivy include/monsters/ivy`): 0 errors, 66 warnings
before and after.

#### Done

* `struct IvyDrawable` (private view of byte +7) removed: it is
  `SceneActorAnimationSequenceDrawable.sprite.priority`.
* Enums in `ivy.h`: `IvyAnimationSlot`, `IvyControlKind`, `IvyAction`, `IvyBehavior`; applied to
  every SetControl / SelectDirectional* / SetState / SetPhase / SetBehavior in the Ivy range.
* Members: `field636` → `unusedHoldValue`, `startTick` → `startPresses`, `holdTicks` →
  `escapePresses` (evidence: `LinkPlayer_AdvanceActionTick` counts d-pad presses in
  `facingChangeEffects`; CountMove_Grab uses the same escape rule).
* Packed collider vectors in `Ivy_InitializeContactColliders` through
  `union SceneActorRegistryPackedPosition` instead of `*(u32 *)((u8 *)&v + 4)`.
* Locals: `arg0` → `actor` / `ivy`; `IsIdle` → `PlayerIsDown`; `Ivy_TicksHeld` →
  `Ivy_PressesSinceGrab`; `sIvyCallbacks294` → `sIvyWithdrawnHandlers`; unused
  `#define SceneActorControl_UpdateDirectionalIdle` removed; US spelling in comments.

#### Renames (symbols/functions.csv, coverage, pilot, portcov, BUGS.md)

SceneActorReaction_PlayHiddenCue → Ivy_Rise; Ivy_EnterDisabledState → Ivy_Sink;
SceneActorReaction_FinishAnimation17 → Ivy_RetractAfterGrab;
SceneActorControl_UpdateAnimationTransition → Ivy_UpdateHitRecoil;
Ivy_UpdateRestartFlags → Ivy_Wither; SceneActorControl_WaitForTarget → Ivy_WaitForAdjacentTarget;
SceneActorControl_UpdateTargetApproachPhase → Ivy_RiseFromHiding;
Ivy_ClearAnimationRestartFlag → Ivy_StayReleased;
SceneActorControl_HideAndDisableCollision → Ivy_HideAfterDefeat; plus the other renames of
commit 11fbd04470 (14 in all).

#### Could not name

* `unknown624[8]`, `unknown630[4]`, `unknown63F` in `struct Ivy` (no reads in the tree).
* `unusedHoldValue`: written from `P`, never read.
* `Ivy_UpdateInactiveState`, `Ivy_Sink`, `Ivy_NotifyGroup`: no callers; roles guessed.
* `Ivy_FindNearestPlayer` keeps `((struct Player **)0x02000580)[0]` (with a comment):
  `gPlayers[0]` changes the literal pool. Also reads `SceneActorChasePlayer` with a raw-offset.

#### Needs a change outside my slice

* **Sword code in the Ivy directory.** From `Ivy_InitColorTransition` (080F1C08) to the end of
  `ivy.c`, plus `child_group.c`, `ivy_child.c`, `PhaseObject_*`, `ColorPulse_*`,
  `Ivy_UpdatePositionTransition.c`, `Ivy_WaitForSecondaryActionCompletion.c`: all of it is the
  Sword task. `struct PhaseObject` (`include/monsters/ivy/phase_object.h`, 0xDA4) is a view of
  `struct SwordTask` (`include/monsters/sword/sword_task.h`): 134 offsets agree, ~10 differ only
  in name or sign (field64/offsetX, field84/contactReward, fieldD52/pulseDuration,
  fieldD53/actionCompletions, defeated/pulseMode, variant/attackMode, animation/damagePalette,
  ticks/frame, onContact/secondaryUpdate, fieldCEC/hitUpdate, colorUpdate/phaseUpdate).
  The fold edits `sword_task.h` and the move to `src/monsters/sword/` belongs to the Sword
  owner; I left it. Private views to fold at the same time: SwordGroup, SwordChild,
  DamageChildGroup, IvyPaletteBuffers, SwordContact, SwordContactOwner,
  SwordComponentOnChildContact. The misprefixed names (Ivy_*/PhaseObject_*/ColorPulse_*/
  ChildGroup_*/Armor_PlacePrimaryCollider/Armor_UpdateOrbitingColliders/Ivy_OnDestroy) should
  become Sword_* in the same change.
* `Player` has no named member for the slot pointer table address; `gPlayers` exists in
  `include/player/slots.h` but the literal pool steers.

#### For the Fable list

* `Ivy_FindNearestPlayer`: make `gPlayers[0]` match (literal pool).
* `Ivy_UpdateGrabAttack`, `Ivy_UpdateHold`, `Ivy_UpdateDefeat`, `Ivy_Init`: parked-constant
  literal-locals and field-address steering warnings remain.
* `Ivy_ResumeContact` logic is written out inline in `Ivy_RetractAfterGrab` and
  `Ivy_WaitForAdjacentTarget`; calling the helper there is untried.

### Lun (read-monsters) — branch claude/wk-read-monsters-lun, tip fcdd662f62

#### Numbers
| | before | after |
|---|---|---|
| readability hard / minor (`tools/readability.py --list src/monsters`, lun.c rows) | 19 / 12 | 10 / 17 (measured one commit before tip; the last commit only swaps 6 calls for a helper) |
| linter (`concessions.py --summary src/monsters/lun.c include/monsters/lun.h`) | 0 errors / 62 warnings | 0 / 62 |

`tools/check.py src/monsters/lun.c` MATCH (16116 bytes + .data) at every commit; a deliberate
mismatch (direct `colliderB.flags |=`) was reported as 11 differing bytes and reverted, so the
check does fail. `tools/portcov/judged.py --check` passes. No ROM build.

#### Structure
- `struct Lun` (0x44C, size unchanged) has one truthful layout with named members: `flags`
  (enum LunFlag), `drainPeriod`, `shakeOffTurns`, `effectBuildup`, `spawnGroundHeight`,
  `curveTime`, `hoverPhase`, `swayStep`, `sway`, `shakeCount`, `shakeCounterStart`,
  `curveSubject`, `curveStart` (route / player union: holds the player's last position while
  latched), `curveEnd`, `driftMotion`, `route` (registry / cursor), `chaseDuration`, `chaseTimer`.
- Enums: LunVariant, LunPlayerEffect, LunFlag, LunAction, LunAlert, LunBehavior,
  LunAnimationSlot, LunControlKind; defines LUN_HOVER_HEIGHT(_LOW), LUN_LATCH_REACH,
  LUN_WANDER_HEIGHT. Handler tables use designated initializers.
- Raw offsets gone: slope bytes `((u8 *)p)[4]/[0]` → `(u8)p->z / (u8)p->x`;
  `gPlayers[0] + 0x30` → `&gPlayers[0]->position`; drawable `+0x2C/+0x68/+0x20` → the
  sequence/tile drawable structs (as in bee.c); `(*(u8 **)gPlayers)` → `gPlayers[0]`.
- The two vanargand boss headers are no longer included (EffectCollision_Disable replaced by
  `Lun_DisableCollider`, mirroring `Lun_EnableCollider`). Hand-rolled random-table reads
  replaced by `Random_NextSample`; `Scale12` by `Math_ShiftTowardZero`. Dead prototypes
  (Bee_*, Centipede_*, CpuSet, Div, Player_*) and alias `#define`s removed.

#### Renames (functions.csv with new comments; coverage, pilot, portcov tests, spellings.py carried)
Lun_HandlePlayerContact→Lun_TryLatchOnPlayer, ActorBehavior_TickParticipantProgress→Lun_UpdateLatched,
Lun_UpdateDirectionalPoseNoSelect→Lun_UpdateDriftPose, Lun_OnSpecialAnimation→Lun_ShowThrownPose,
Lun_UpdateDirectionalPose→Lun_UpdateHoverPose, Lun_TurnTowardSavedDirection→Lun_TurnTowardNextDirection,
Lun_UpdateWaitingAnimation→Lun_UpdateAlertPose, Lun_ResumeAfterLiftPenalty→Lun_RecoverFromHit,
Lun_ApproachMovementTarget→Lun_UpdateHitKnockback, Lun_FollowRoute→Lun_Wander,
Lun_DecayRouteMotion→Lun_TurnToDestination, Lun_ChooseMovementDestination→Lun_WaitThenWander,
Lun_UpdateTimedRecovery→Lun_UpdateRecovery, Lun_UpdateLaunchedReaction→Lun_UpdateThrownOff,
Lun_InitMotionPreset→Lun_InstallActionTable, Lun_BeginLinkedIdleReaction→Lun_ScriptThrowOff,
ActorContact_InitializeBodyAndSecondary→Lun_InitColliders, Lun_GetRouteProgressRate→Lun_GetCurveSpeed,
Lun_SetMovementEndpoints→Lun_SetCurveEndpoints, Lun_StepCurveMotion→Lun_StepCurve,
Lun_ResetMovementState→Lun_ResetRoute, SceneActorControl_ResetCollisionFlags→Lun_ResumeHover,
Lun_BeginMoveToPosition→Lun_BeginCurveTo, SceneActorControl_ResetTargetFlags→Lun_StopChase,
RouteActor_UpdateRandomDestination→Lun_UpdateChaseTimer, RouteActor_ReflectAtRaisedTerrain→Lun_BounceOffRaisedTerrain,
Lun_OnTargetCheck→Lun_CheckPlayerInReach, Lun_EnterIdleOrCopyCell→Lun_StartOrRenewChase,
SceneActorControl_ConsumeLiftFlagPenalty→Lun_ReleasePlayer, Lun_UpdateMovement→Lun_UpdateHoverAndChase,
Lun_RenewPlayerRoute→Lun_ChasePlayer, Lun_FollowParticipantDisplacement→Lun_RideOnPlayer,
Lun_InitSecondaryActionTable→Lun_InstallBehaviorTable, RouteActor_UpdatePlayerDestinationPhase→Lun_AlertStartChase,
Lun_ChooseDelayedDestination→Lun_AlertWanderAway, Lun_InitReactionTable→Lun_InstallAlertTable,
Lun_PlayResponseAndResetState→Lun_OnHit, Lun_OnPlayerTargetInit→Lun_Update, Lun_GetDirectionalFrame→Lun_GetFacingFrame.

#### Could not name
`unknown3DE`, `unknown3FC` (0x18), `unknown440`, `unknown446`; route cursor `unknown3`;
`spawnGroundHeight` is write-only. What `Lun_IsPlayerLow` (passage state + interaction mode 5)
and player action mode 4 are on screen. Status bit 0x100000 ("hovering"), motion flags 8
("strong hit") and 0x100 ("chasing"), behaviorFlags 0x2000/0x10000 are shared RoomActor bits
left as literals. Keyword `l` is read twice: MonsterInit reads it as attachment limit/restart
and Lun_Init takes its first value as `chaseDuration` — confirm in a room script.

#### Needs a change outside my slice
- `parked-constant literal-local via SceneActorChase_SetControl` (most minor rows) comes from
  the shared chase header inline.
- `Lun_CheckPlayerInReach` / `Lun_Update` read the player through `struct SceneActorChasePlayer`
  (padding view of Player); needs a real Player member in the scene/player headers.
- Names for the shared RoomActor bits above belong in room_actor.h.
- `EffectCollision_Disable` lives in a vanargand header but is a generic ContactCollider op.

#### For the Fable list
- Hard left: Lun_TurnTowardNextDirection (drawable view casts), Lun_UpdateHitKnockback
  (motionFlags read through the signed `SceneActorReactionMotionFlags` view — the sign
  extension is in the match), Lun_CheckPlayerInReach (gotos, player view), Lun_ResumeHover
  (literal-local masks), Lun_ReleasePlayer (`(struct Lun *)` re-cast of context), Lun_Init.
- Direct `collider.flags |= 4` in Lun_UpdateHitKnockback costs 11 bytes; only an inline matches.
- Lun_WaitThenWander and Lun_AlertWanderAway still split `target`/`endpoint` pointers to the
  same local.

### read-monsters wave 4: Slime

Branch `claude/wk-read-monsters-slime` (from `claude/wk-read-monsters` 14346d4bc6):
e53b261a68 (enums, renames, crush hit on RoomActor members), 83df1a60fc (collider fields, Init
locals). `tools/check.py src/monsters/slime.c`: MATCH (0 differing bytes, .data MATCH).

#### Census (`tools/readability.py --list src/monsters`, slime.c)

| | before | after |
|---|---|---|
| functions listed | 36 | 32 |
| hard | 18 | 13 |
| minor | 18 | 19 |
| placeholder-name findings | 11 | 1 (inside the `BURST` macro, tokens only) |
| magic-number findings | 8 | 4 (state-3/withdrawn behavior literals, no enum applies) |

Linter (`concessions.py --summary slime.c slime.h`): 0 errors, 78 warnings before and after
(32 field-address, 4 store-helper, 1 single-use-predicate, ...).

#### Structure

`struct Slime` stays `RoomActor base` + own members (the layout was already truthful). Added
`enum SlimeColor`, `SlimeFlag`, `SlimeReactionRequest`, `SlimeControlKind`, `SlimeAction`, the
green hit-flag sets, `SLIME_LAUNCH_THRESHOLD`. `enrageCount` → `launchCharge`.
`Slime_TakeCrushHit` now takes `struct ChaseActor *` and writes RoomActor members
(`reactionDirection`, `hitOwners`, `colliderA.cost`, `reactionSoundVariant`, `hitAttributes`,
`hitReactionFlags`, `hitResultFlags`) instead of `SceneActorMotionView` offset fields.

#### Renames (functions.csv, coverage/*.tsv, foundry_families.csv, portcov tests, pilot tactic)

RollMoveFlag→Jiggle, StartWalkChoice→PlayIdleLoop, StartRandomWait→BeginWait,
UpdateReturnToIdle→EndWait, UpdateRandomWait→PlayWaitAtRandomSpeed, TickWaitTimer→HoldWait,
UpdateWalkTransition→EndIdleLoop, ConvergeReactionMotion→UpdateKnockback,
UpdateShake→ShakeBeforeLeap, UpdateLaunch→UpdateLeap, UpdateStill→LandFromLeap,
UpdateActionScript→AlertRunFindScript, SetSecondaryStateTable→InstallAlertHandlers,
SetPrimaryStateTable→InstallActionHandlers, RestoreSavedTarget→Stand, ApproachSavedTarget→Wander,
RunUpdateThenWait→WaitWhileTargetNear, TryEnrage→CheckTargetInReach, ResolveDamageReaction→OnHit,
ProcessPendingStateChange→ConsumeWaitRequest, RunPendingActionScript→Split,
GetRandomVariantFlags→RollGreenHitFlags (all `Slime_`);
SceneActorMotion_RefreshGroundHeight→Slime_CheckRisingGround,
SceneActorMotion_ArmPrimaryCollider→Slime_TakeCrushHit;
Slime_Update→Slime_OnUpdate (it is `onUpdate`), Slime_OnMessage→Slime_Update (it is the registry
`update`, as Lun_Update). `portcov/judged.py --check` passes. notes/ and PROGRESS.json untouched.

#### Could not name

`unknown3DC[4]`, `unknown3F4[0x10]` (no access in slime.c); the green hit-flag bits
0x400008/0x200004; profile entry numbers 1, 3, 10, 14–18; withdrawn behavior 2 after defeat;
`Slime_ResetIdlePlayback`, `Slime_OnUnusedEvent`, `Slime_OnUnusedControlEvent` kept.

#### Needs a change outside my slice

* `gPlayers[0]` cast to `struct SceneActorChasePlayer *` to read `target.position`
  (CheckTargetInReach, FollowPlayer, Update): raw-offset findings; needs Player to expose the
  chase target (include/player or scene/motion headers).
* "parked-constant via SceneActorChase_SetControl" on most controls comes from the shared inline.
* `drawable[7] = 1` in Slime_Init (sequence drawable byte 7) and the tile-drawable casts in
  `Slime_ReadPalette` need named members in the shared drawable structs.

#### For the Fable list

* `Slime_EmitTargetedReactionBurst` / `Slime_EmitScatteredReactionBurst`: 32 field-address
  warnings from address-taking helper inlines; rewriting from the ROM is the way out.
* `Slime_EmitDeathDebris`: the `BURST` macro; an inline taking `&velocity` mismatches by 6675
  bytes (tried).
* `Slime_ShakeBeforeLeap`: using the `sequence` local for `Anim_SetDurationScale` mismatches
  (141 bytes); the double cast stays.

### Ghost (read-monsters, wave 3)

Branch `claude/wk-read-monsters-ghost`, tip ac7b101d39 (from 2cd99d83b9).

#### Commits
* 07c2d2aabd: 31 function renames; carried into symbols/functions.csv, rom_data.csv,
  foundry_families.csv, coverage/{trace,frontier,ledger}.tsv, docs/BUGS.md,
  docs/DATA_TRACKING.md, tools/portcov/stage_specs.py, portcov test json, src/monsters/lun.c
  comment. `judged.py --check` passes.
* 121f75aad9: enums GhostFlag, GhostAction, GhostBehavior, GhostAlert, GhostAnimationSlot,
  GhostControlKind and four named constants in ghost.h; 16 member renames; placeholder locals
  (a, arg0, m, t, g, f, v, route→ghost) renamed; two hand-copied terrain-height switches with
  `((u8 *)p)[4]` reads replaced by the existing `Ghost_GetRouteEndpoint`; size check 0x62C.
* ac7b101d39: `~CONTACT_COLLIDER_DISABLED` in Ghost_DrainPlayer.

All checks: `tools/check.py src/monsters/ghost.c` MATCH, `src/monsters/lun.c` MATCH.

#### Numbers
| | before | after |
|---|---|---|
| readability hard | 18 | 15 |
| readability minor | 21 | 19 |
| linter errors / warnings | 0 / 115 | 0 / 115 |

#### Renames (old → new)
Ghost_FollowDrainedPlayer→Ghost_DrainPlayer, Ghost_FollowPlayerLoop→Ghost_CirclePlayer,
Ghost_PursuePlayerLoop→Ghost_ChasePlayer, Ghost_AdvanceApproachRoute→Ghost_Swoop,
Ghost_FollowRoute→Ghost_FlyToDestination, Ghost_DecelerateMovement→Ghost_TurnToDestination,
Ghost_ChooseRouteDestination→Ghost_IdleThenWander, Ghost_RecoilTowardEndpoint→Ghost_Recoil,
Ghost_ChooseMovementDestination→Ghost_WanderAfterLosingTarget,
Ghost_UpdateRandomDestination→Ghost_TickGiveUpPursuit, Ghost_ClearActionFlags→Ghost_EndPursuit,
Ghost_BeginContactReaction→Ghost_GrabPlayerOnContact,
SceneActorBehavior_OnContactForward→Ghost_OnBodyContact,
Ghost_UpdateEnergyDrainAnimation→Ghost_UpdateDrainControl,
Ghost_SelectRandomRouteEntry→Ghost_PickRandomRoutePoint,
SceneActor_EndLinkedReaction→Ghost_ReleasePlayer,
SceneActor_BeginLinkedIdleReaction→Ghost_CommandReleasePlayer,
SceneActor_EasePlayerHeight→Ghost_HoverAbovePlayer,
SceneActor_InitLinkedReactionColliders→Ghost_InitColliders,
SceneActor_InitLinkedSprites→Ghost_InitAfterimages,
ActorContact_TickAuxiliaryTimers→Ghost_TickAfterimages,
Ghost_RemoveAuxiliarySprites→Ghost_RemoveAfterimages,
ActorVisibility_TickRevealDelay→Ghost_TickTouchReveal,
ActorTick_DecrementCounterAA→Ghost_TickAttachmentTimer,
ActorContact_UpdateColliderPositions→Ghost_UpdateColliderPositions,
Ghost_InitMotionPreset→Ghost_InstallActionTable, Ghost_InitActionTable→Ghost_InstallBehaviorTable,
Ghost_InitReactionTable→Ghost_InstallAlertTable, Ghost_InitEffectTable→Ghost_InstallScriptedTable,
Ghost_GetBehaviorCode→Ghost_GetMoveSpeed, Ghost_UpdateDirectionalPoseB→Ghost_UpdateMovingPose.

#### Could not name
* Flag 0x1 (cleared with 0x10 in Ghost_ReleasePlayer, never read); GHOST_FLAG_SWOOP_AWAY has
  no setter here.
* unknown5B1, unknown5BF, unknown5C2, unknown5DC, unknown620, unknown626; GhostRouteCursor
  unknown13; approachDistance has no reader.
* Ghost_TestDestinationFlags(actor, 0x120) mask meaning.

#### Tried, did not match (reverted)
* `actionFlags = &context->flags` in Ghost_EndPursuit (the cast form is what matches).
* `actor->base.colliderA.flags &= ~CONTACT_COLLIDER_DISABLED` for the `0xFFFB` block.

#### Needs a change outside my slice
* Functions take `struct ChaseActor *` because the shared SceneActorChase_* / Terrain helpers
  do (scene lane); a Ghost never uses the chase group. Retyping needs RoomActor-typed helpers.
* `(struct SceneActorChasePlayer *)gPlayers[0]` view casts (Swoop, CirclePlayer, ChasePlayer,
  OnActorUpdate) and Player.unk2D (player facing, UpdateFacingTrigger) belong to the player
  header.
* Store-helper steering warnings (15) come from the shared MonsterInit_* setters.

#### For the Fable list
* Ghost_UpdateVisibility: three gotos and parked masks; a whole-function rewrite from the ROM.
* Ghost_TickVisibilityTransition / Ghost_RequestVisibility: parked-constant mask locals.

### Octopus: note

Branch `claude/wk-read-monsters-octopus`, tip d4331b1e9d, pushed. 7 commits on top of
14346d4bc6. Every unit passes `tools/check.py src/monsters/octopus.c` (MATCH, .data MATCH), and
`tools/portcov/judged.py --check` passes.

#### Census

**Linter** (`concessions.py --summary`, octopus.c + octopus.h):

| | before | after |
|---|---|---|
| errors | 0 | 0 |
| warnings | 50 | 47 |

- literal-local: 12 → 8.
- literal-param: 24 → 25 (`MonsterInit_SetMotionFlags(actor, ROOM_ACTOR_PLACEMENT_HIDDEN)` is now counted as a named literal parameter).

**Readability** (`readability.py src/monsters/octopus.c`):
- Before, only 18 of the 46 functions were scored. The other 28 had names that the renames replaced in functions.csv, so the old file can't be matched against them.
- On those 18 functions the score went from 88 to 66 points:

| function | before | after |
|---|---|---|
| UpdateHold | 14 | 10 |
| ReturnToRoutePoint | 19 | 13 |
| Init | 20 | 17 |
| Throw | 8 | 5 |
| Defeat | 7 | 4 |

- All 46 functions now: 145 points; 16 hard, 15 minor, 18 clean.
- Kinds removed: placeholder-name 4 → 0, raw-offset 4 → 1, magic-number 7 → 1.
- What remains is mostly view-casts of `actor->base.drawable`, which is a `void *` in the shared RoomActor, plus literal parameters to shared helpers.

#### Structure

- `struct Octopus { struct ChaseActor chase; ... }`; 0x624-0x62B is now `struct OctopusDefeatMotion defeatMotion` (`spinSpeed` at +6).
- Private view `struct OctopusDrawable` folded: its byte +7 is `SceneActorAnimationSequenceDrawable.sprite.priority`.
- Raw drawable offsets replaced with shared structs:
  - +0x48 sequence;
  - +0x1C/+0x40 position;
  - +0x20 tile;
  - +0x2C/+0x68 palette.
- `player + 0x24` is now `&SceneActorChasePlayer.target`.
- `*(u32 *)target` is now `body->id`.
- `(*(u8 **)gPlayers)[0x4F4]` is now `gPlayers[0]->facingChangeEffects`.
- The defeat's hand-rolled flag block is now `ActorStatus_SetDrawableFlags` / `ActorStatus_ClearDrawableFlags`.
- Enums in the header: `OctopusAnimationSlot`, `OctopusControlKind`, `OctopusAction`, `OctopusBehavior`, `OctopusWithdrawnStep`, plus `OCTOPUS_TARGET_ACTOR`. Members renamed `startTick`/`holdTicks` → `startPresses`/`escapePresses` (Ivy's names).

#### Renames (symbols/functions.csv, coverage tsvs, foundry_families, portcov conformance, BUGS.md)

28 renames:

| old | new |
|---|---|
| UpdateActiveCollider | Octopus_UpdateActiveState |
| SceneActor_BeginReactionAnimation | Octopus_Emerge |
| SceneActor_EndReactionAnimation | Octopus_Submerge |
| ApplyHeldTargetDamage | Octopus_ShootAtTarget (low) |
| UpdateCaptureAttack | Octopus_UpdateGrabAttack |
| SceneActorReaction_PlayEntry17 | Octopus_RetractAfterGrab |
| ReleaseCapturedTarget | Octopus_SlamCapturedTarget |
| SetAnimationRefreshFlag | Octopus_DisableAttackCollider |
| SceneActorReaction_WaitHiddenForAdjacentTarget | Octopus_WaitHiddenForTarget |
| ReacquireAdjacentTarget | Octopus_EmergeThenGrab |
| AwaitTargetControl | Octopus_WatchForNearbyPlayer |
| WaitForAdjacentTarget | Octopus_WaitForAdjacentTarget |
| RestoreAfterControl | Octopus_SinkThenRest |
| StartHoldControl | Octopus_WaitForHold |
| ClearStateChangedFlag | Octopus_StayRetracted |
| EnterThrowPhase | Octopus_WaitThenThrow |
| EnterReleasePhase | Octopus_WaitThenSlam |
| ClearAnimationRestartFlag | Octopus_StayUntilIdle |
| ReturnToIdle | Octopus_WithdrawWhenDone |
| BeginHiddenCollisionless | Octopus_HideWithoutCollision |
| PlayReactionAndBeginTransition | Octopus_OnDamage |
| UpdateCaptureMotion | Octopus_ResetPlacement |
| SceneActorCollision_InitCompactBody | Octopus_InitColliders |
| SceneActorTarget_FindNearbyPlayer | Octopus_FindNearbyPlayer |
| SceneActorReaction_FindAdjacentTarget | Octopus_FindAdjacentTarget |
| InitControlPresets | Octopus_InstallStateTables |
| UpdateInteraction | Octopus_UpdateCallbacks |
| GetAnimationStatus | Octopus_GetHeldPose |

`symbols/function_renames.csv` (a history file) was left alone.

#### Could not name

- `captureFlags` (only cleared here; Ivy's bits).
- `holderActorId` (nothing sets it).
- `defeatMotion.unknown0`, `unknown63B`.
- Player status bits 0x1000/0x10000/0x40000 in `Octopus_FindNearbyPlayer`.
- Hit-response kinds 0/1/2 of `SceneActorReaction_ApplyHitResponse`.
- Player pose 3 in `Player_BeginPositionRequest`.
- Placement-flag bits 0x40/0x100/0x2000000.
- `Octopus_UpdateIdleState` (never installed).

#### Needs a change outside my slice

- `SceneActorChase_SetBehavior(actor, n)` selects state 0, phase **0**, action n, not a behavior. Its name misleads in every family; it should be something like `SceneActorChase_SetAction` (include/monsters/scene_actor_chase_step.h).
- `MonsterInit_SetMotionFlags` writes `placementFlags`. It should be renamed `MonsterInit_SetPlacementFlags` (include/scene/actor/scene_actor_init_actor.h).
- `actor->base.drawable` is a `void *`. A union or tagged drawable type in RoomActor would remove most of the remaining view-casts.
- Player `facingChangeEffects` (+0x4F4) is the d-pad press counter that frees grabbed players (Ivy and Octopus). The comment in player.h ("bits zero/one enable/select facing cue") should be revisited.

#### For the Fable list

- `Octopus_UpdateDefeat` still reaches `spinSpeed` by byte offset (`context + 0x62A`). As a member (`octopus->defeatMotion.spinSpeed`) the store's address computation is scheduled differently: `strh [r2,r7]` for the 0x2EE store, which shortens the function by 4 bytes. I tried:
  - a pointer local;
  - a temp for the value;
  - an inline setter.
- `Octopus_FindNearbyPlayer` still declares `gUnknown_02000580` (= gPlayers). Read through gPlayers, the slot-0 load CSEs with the loop's base; the original had two names or a different expression.
- `MAP_WIDTH` stays a local macro. `SceneActorTerrain_Width()` as an inline reorders `Octopus_FindAdjacentTarget`'s switch tails (jump2 cross-jumping).
- `Octopus_Init`:
  - keeps `heap[7] = 1` (sprite priority): the struct-member store shifts two stack slots;
  - needs `OctopusInit_ResetCapture(void *)` for the same reason.

### Spider (read-monsters wave 4): note

Branch `claude/wk-read-monsters-spider`, tip cfa36e61b7 (pushed). Unit check
`tools/check.py src/monsters/spider.c`: MATCH (15172 bytes text, 112 bytes data) after every commit.

#### Census
* Linter (`concessions.py --summary spider.c spider.h`): 0 errors / 56 warnings before and after.
* Readability (`readability.py --list src/monsters`, spider.c):
  * Before: 11 listed (5 hard, 6 minor). Only the `Spider_`-prefixed functions were scored; 16
    functions carried `SceneActor*` prefixes and were not counted.
  * After: 27 listed (11 hard, 16 minor) over the whole family.
  * Of the 11 scored before, `Spider_InitColliders` and `Spider_Create` are clean.
  * `Spider_Init` lost its placeholders, raw 0x360 and magic state numbers.
  * Remaining hard findings are mostly the counted `literal-local` parks behind SetControl, plus the
    `SceneActorChasePlayer` views.
* Removed: raw `+0x360` (x3), `drawable + 0x48/0x20` (x3), `timer418` view, `struct Z`; placeholders
  `arg0` `tmp` `extra` `flag` `s` `w` `m` `q`-as-name.

#### Renames (functions.csv, coverage/*.tsv, BUGS.md, foundry_families.csv, portcov tests, two tool docstrings)
| Old | New |
|---|---|
| SceneActorContact_ApplyWithinBounds | Spider_OnBodyContact |
| SceneActorReaction_ResumeEntryTarget | Spider_WaitForRetreatGate |
| SceneActorControl_UpdateEntryWait | Spider_WaitForNavigateTurn |
| SceneActorControl_UpdateRouteResponse | Spider_WaitForRetreatTurn |
| SceneActorRoute_ResetStep | Spider_ResetRoute |
| SceneActorPlacement_TriggerTetherAction | Spider_TryRouteToCoffin |
| SceneActorPlacement_UpdateTetherTimer | Spider_UpdateCoffinTimer |
| SceneActorPlacement_UpdateMovementSlowdown | Spider_UpdateLightSlowdown |
| SceneActorPlacement_BeginContactRoute | Spider_RetreatFromSpotted |
| SceneActorPlacement_SelectPlayerApproach | Spider_WatchForPlayerAhead |
| SceneActorPlacement_BeginNearbyPlayerContact | Spider_WatchForNearbyPlayer |
| SceneActorPlacement_BeginDefaultResponse | Spider_OnHit |
| SceneActor_IsWithinTetherRange | Spider_IsNearCoffin |
| Spider_ClearGroupFlag | Spider_UpdatePursuitFlag |
| Spider_ApproachRouteProbe | Spider_UpdateRetreat |
| Spider_UpdateContactWindup | Spider_UpdateShotWindup |
| Spider_WaitForContactWindup | Spider_WaitForShot |
| Spider_UpdateLandingMotion | Spider_UpdateHitKnockback |
| Spider_UpdateHiddenRecovery | Spider_UpdateDrop |
| Spider_SelectRecoveryRoute | Spider_Pause |
| Spider_SelectActiveAnimation | Spider_OnWalk |
| Spider_SelectIdleAnimation | Spider_OnStand |
| Spider_AdvanceTurnAnimation | Spider_OnTurn |
| Spider_SetBehaviorTables | Spider_InstallBehaviorTables |

Other renames:
* Inline: Spider_BeginContact → Spider_BeginRetreat.
* Members: windupTarget → shotTarget, recoveryDelay → pauseFrames, tetherTimer → coffinTimer.
* New enums: SpiderBehavior, SpiderAnimation, SpiderControlKind. struct SpiderShadows moved to the header.

`judged.py --check` passes.

#### Could not name
* `RoomActor.unknown2BA` (Spider_UpdateDefeat; shared header).
* Contact flag 0x1000 (Spider_OnBodyContact); motion bits 0x100, 0x20, 0x4000.
* Status bit 0x10 ("landed", set by SceneActorMovement_UpdateAirborne); placement bit 0x800 (hidden).
* What SceneActorControl_CreateFromPosition spawns in Spider_Pause.
* Animation slot 14 (pause).

#### Needs a change outside my slice
* SceneActor_IsFacingNearbyTarget, SceneActorPhase_SelectLinkedAnimation and
  SceneActor_DispatchContextAction are not defined in spider.c. They live in vorn, skeleton and
  src/scene, so I left them.
* room_actor.h: name `unknown2BA`; give a status-flag enum value for 0x10 (landed) and a placement
  value for 0x800 (hidden) to replace the locals.
* SceneActorChasePlayer views (`Spider_BeginPlayerPursuit`, `Spider_WatchFor*`) need the real player
  struct members (src/scene / player headers).
* `SceneActorVisibility_IsHidden` reads through SceneActorRegistryTileDrawable padding (scene).

#### For the Fable list
* `Spider_SelectRandomEntry`: dropping the `route = current` alias costs 14 insns (register
  allocation). Steering kept and visible.
* `Spider_Pause`/`Spider_UpdateDrop`: `spider->flags &= ~X` does not match. The clear goes through the
  s16 bitfield view `struct SceneActorReactionMotionFlags` (helper `Spider_ClearFlagBits`).
* `Spider_WaitForRetreatGate`: needs the `group` local; the direct `actor->group.common.gate.counter`
  reshuffles 211 insns.
* `u32 shortDelay = 60` and `wanderTimer = moved` are unchanged (predate the batch).
