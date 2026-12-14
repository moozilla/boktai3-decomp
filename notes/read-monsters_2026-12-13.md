# Readability lane read-monsters (`src/monsters/`), 2026-12-13

Tags: #readability #monsters #structs #armor

## Hand-off

Branch `claude/wk-read-monsters` from origin/main 79c58aaec8. Slice: `src/monsters/` and the
headers only it uses (`include/monsters/`). Other lanes own `src/scene/` and `src/bosses/`;
`include/bosses/boss_actor.h` is not edited here.

Status: shared-base finding written (below and `docs/subsystems/monsters.md`); families in
progress are listed under "Families".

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

(in progress)

## Could not name

## Needs a change outside my slice

## For the Fable list
