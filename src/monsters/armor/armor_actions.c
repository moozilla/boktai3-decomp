#include "system/game_state/enemy_defeats.h"
#include "global.h"
#include "monsters/armor/actor_controller.h"
#include "monsters/armor/armor_player_status.h"
#include "player/player.h"
#include "engine/ram.h"
#include "engine/engine_pause.h"
#include "script/script_call_arguments_layout.h"

/* ARMOR_BEHAVIOR_FACE_AND_SWING: turn to the cardinal direction of the player, then swing. */
void Armor_BehaviorFaceAndSwing(struct SceneCombatActor *actor)
{
    switch (actor->behaviorPhase) {
        case 0: {
            s32 angle = Math_Atan2(gGameState->positionX - actor->body.position.x,
                                   gGameState->positionZ - actor->body.position.z);
            angle = (angle + 0x20) & 0xc0;
            if (actor->heading != angle)
                ActorController_StartTurn(actor, angle);
            else if (Armor_TryStartAction(actor, ARMOR_ACTION_SWING))
                actor->behaviorPhase = 1;
            break;
        }
        case 1:
            if (actor->actionPhase == ARMOR_PHASE_DONE)
                actor->behaviorPhase = ARMOR_PHASE_DONE;
            break;
    }
}

void Armor_BehaviorFaceAndSlam(struct SceneCombatActor *actor)
{
    switch (actor->behaviorPhase) {
        case 0: {
            struct ContactPosition player;
            s32 angle;
            player.x = gGameState->positionX;
            player.y = gGameState->positionY;
            player.z = gGameState->positionZ;
            angle =
                Math_Atan2(player.x - actor->body.position.x, player.z - actor->body.position.z);
            angle = (angle + 0x20) & 0xc0;
            if (actor->heading != angle)
                ActorController_StartTurn(actor, angle);
            else if (Armor_TryStartAction(actor, ARMOR_ACTION_SLAM))
                actor->behaviorPhase = 1;
            break;
        }
        case 1:
            if (actor->actionPhase == ARMOR_PHASE_DONE)
                actor->behaviorPhase = ARMOR_PHASE_DONE;
            break;
    }
}

void Armor_BehaviorFaceAndSlamForward(struct SceneCombatActor *actor)
{
    switch (actor->behaviorPhase) {
        case 0: {
            struct ContactPosition player;
            s32 angle;
            player.x = gGameState->positionX;
            player.y = gGameState->positionY;
            player.z = gGameState->positionZ;
            angle =
                Math_Atan2(player.x - actor->body.position.x, player.z - actor->body.position.z);
            angle = (angle + 0x20) & 0xc0;
            if (actor->heading != angle)
                ActorController_StartTurn(actor, angle);
            else if (Armor_TryStartAction(actor, ARMOR_ACTION_SLAM_FORWARD))
                actor->behaviorPhase = 1;
            break;
        }
        case 1:
            if (actor->actionPhase == ARMOR_PHASE_DONE)
                actor->behaviorPhase = ARMOR_PHASE_DONE;
            break;
    }
}

void Armor_BehaviorSpin(struct SceneCombatActor *actor)
{
    if (actor->behaviorPhase == 0) {
        if (Armor_TryStartAction(actor, ARMOR_ACTION_SPIN) != 0)
            actor->behaviorPhase = ARMOR_PHASE_DONE;
    }
}

void Armor_BehaviorFaceDown(struct SceneCombatActor *actor)
{
    switch (actor->behaviorPhase) {
        case 0:
            if (Armor_TryStartAction(actor, ARMOR_ACTION_FACE_DOWN) != 0)
                actor->behaviorPhase = 1;
            break;
        case 1:
            if (actor->actionPhase == ARMOR_PHASE_DONE)
                actor->behaviorPhase = ARMOR_PHASE_DONE;
            break;
    }
}

/* Spawn points by facing quadrant; a facing uses its entry and the next. */
static const struct ContactPosition sArmorPairedProjectileOffsets[] = {
    {89, 128, -89}, {89, 128, 89}, {-89, 128, 89}, {-89, 128, -89}, {89, 128, -89}};

void ActorEffect_Spawn(struct ContactPosition *, struct ContactPosition *, s32, s32, s32, s32, s32,
                       s32, s32, s32);

static inline void Armor_OffsetProjectilePosition(struct ContactPosition *out,
                                                  const struct ContactPosition *base,
                                                  const struct ContactPosition *offset)
{
    out->x = base->x + offset->x;
    out->y = base->y + offset->y;
    out->z = base->z + offset->z;
}

/* Two projectiles at the player, one from each front corner, worth the Armor's attack. */
void Armor_SpawnPairedProjectiles(struct SceneCombatActor *actor)
{
    struct Player *player = gPlayers[0];
    s32 quadrant = actor->heading >> 6;
    s32 i;
    struct ContactPosition position;
    for (i = 0; i < 2; i++) {
        const struct ContactPosition *offset = &sArmorPairedProjectileOffsets[quadrant + i];
        Armor_OffsetProjectilePosition(&position, &actor->anim.position, offset);
        ActorEffect_Spawn(&position, (struct ContactPosition *)&player->position, actor->attack, 20,
                          0x40000, 30, 20, 120, 240, ((i << 6) + actor->heading - 32) & 255);
    }
}

void Armor_BehaviorProjectilePair(struct SceneCombatActor *actor)
{
    u8 phase = actor->behaviorPhase;
    switch (phase) {
        case 0:
            if (Armor_TryStartAction(actor, ARMOR_ACTION_POSE_FLASH)) {
                actor->behaviorPhase = 1;
                actor->behaviorCounter = 0;
            }
            break;
        case 1:
            if (DirectionalActor_TryBeginState(actor, ARMOR_ACTION_POSE_PALETTE)) {
                actor->behaviorPhase = 2;
                actor->behaviorCounter = 0;
                Armor_SpawnPairedProjectiles(actor);
            }
            break;
        case 2:
            if (actor->actionPhase == ARMOR_PHASE_DONE)
                actor->behaviorPhase = ARMOR_PHASE_DONE;
            break;
    }
}

/* ARMOR_BEHAVIOR_SCRIPTED_ATTACK: pose, then run attackScript (keyword 'm') with the
 * Armor's position. */
void Armor_BehaviorScriptedAttack(struct SceneCombatActor *actor)
{
    s32 values[3];
    struct ScriptCallArguments args;
    switch (actor->behaviorPhase) {
        case 0:
            if (Armor_TryStartAction(actor, ARMOR_ACTION_POSE_FLASH)) {
                actor->behaviorPhase = 1;
                actor->behaviorCounter = 0;
            }
            break;
        case 1:
            if (DirectionalActor_TryBeginState(actor, ARMOR_ACTION_POSE_PALETTE)) {
                u32 script;
                actor->behaviorPhase = 2;
                actor->behaviorCounter = 0;
                script = actor->attackScript;
                if (script) {
                    args.count = 3;
                    args.values = values;
                    values[0] = actor->body.position.x;
                    values[1] = actor->body.position.y;
                    values[2] = actor->body.position.z;
                    Script_Call(script, &args);
                }
            }
            break;
        case 2:
            if (actor->actionPhase == ARMOR_PHASE_DONE)
                actor->behaviorPhase = ARMOR_PHASE_DONE;
            break;
    }
}

void SpriteColliderGroup_ActivateParts(struct ArmorLaunchGroup *, s32);

/* ARMOR_BEHAVIOR_LAUNCH_PARTS: pose, send the parts out (100 frames), pose again. */
void Armor_BehaviorLaunchParts(struct SceneCombatActor *actor)
{
    switch (actor->behaviorPhase) {
        case 0:
            if (Armor_TryStartAction(actor, ARMOR_ACTION_POSE_FLASH)) {
                actor->behaviorPhase = 1;
                actor->behaviorCounter = 0;
            }
            break;
        case 1:
            if (actor->actionPhase == ARMOR_PHASE_DONE) {
                SpriteColliderGroup_ActivateParts(&actor->parts, 100);
                if (actor->behaviorCounter > 19) {
                    if (Armor_TryStartAction(actor, ARMOR_ACTION_POSE_PALETTE))
                        actor->behaviorPhase = 3;
                }
            }
            break;
        case 3:
            if (actor->actionPhase == ARMOR_PHASE_DONE)
                actor->behaviorPhase = ARMOR_PHASE_DONE;
            break;
    }
}

void Armor_BehaviorGuard(struct SceneCombatActor *actor)
{
    switch (actor->behaviorPhase) {
        case 0:
            if (DirectionalActor_TryBeginState(actor, ARMOR_ACTION_GUARD))
                actor->behaviorPhase = 1;
            break;
        case 1:
            if (actor->actionPhase == ARMOR_PHASE_DONE)
                ActorController_SetBehavior(actor, ARMOR_BEHAVIOR_GUARD_HOLD);
            break;
    }
}

void Armor_BehaviorGuardHold(struct SceneCombatActor *actor)
{
    if (actor->behaviorPhase == 0) {
        if (DirectionalActor_TryBeginState(actor, ARMOR_ACTION_GUARD_HOLD) != 0)
            actor->behaviorPhase = ARMOR_PHASE_DONE;
    }
}

/* ARMOR_BEHAVIOR_GLIDE: every fourth frame route toward the player on the nav mesh, steer
 * along it and glide. */
void Armor_BehaviorGlide(struct SceneCombatActor *actor)
{
    struct ContactPosition pos;
    if ((actor->behaviorCounter & 3) == 0) {
        pos.x = gGameState->positionX;
        pos.y = gGameState->positionY;
        pos.z = gGameState->positionZ;
        Terrain_ApplyBlocked(&actor->navigation, &actor->body.position, &pos);
    }
    NavMesh_SteerCardinal(&actor->navigation, &actor->body.position, actor->heading, 0x40);
    if (actor->behaviorPhase == 0) {
        if (DirectionalActor_TryBeginState(actor, ARMOR_ACTION_GLIDE))
            actor->behaviorPhase = ARMOR_PHASE_DONE;
    }
}

void Armor_BehaviorGuardSilent(struct SceneCombatActor *actor)
{
    switch (actor->behaviorPhase) {
        case 0:
            if (DirectionalActor_TryBeginState(actor, ARMOR_ACTION_GUARD_SILENT) != 0)
                actor->behaviorPhase = 1;
            break;
        case 1:
            if (actor->actionPhase == ARMOR_PHASE_DONE)
                actor->behaviorPhase = ARMOR_PHASE_DONE;
            break;
    }
}

void Armor_BehaviorGuardBlock(struct SceneCombatActor *actor)
{
    switch (actor->behaviorPhase) {
        case 0:
            ActorController_ForceAction(actor, ARMOR_ACTION_GUARD_BLOCK);
            actor->behaviorPhase = 1;
            break;
        case 1:
            if (actor->actionPhase == ARMOR_PHASE_DONE)
                ActorController_SetBehavior(actor, ARMOR_BEHAVIOR_GUARD_HOLD);
            break;
    }
}

void Armor_BehaviorBreakArmor(struct SceneCombatActor *actor)
{
    switch (actor->behaviorPhase) {
        case 0:
            ActorController_ForceAction(actor, ARMOR_ACTION_SHED_ARMOR);
            actor->behaviorPhase = 1;
            break;
        case 1:
            if (actor->actionPhase == ARMOR_PHASE_DONE)
                actor->behaviorPhase = ARMOR_PHASE_DONE;
            break;
    }
}

void Armor_BehaviorFlinch(struct SceneCombatActor *actor)
{
    switch (actor->behaviorPhase) {
        case 0:
            ActorController_ForceAction(actor, ARMOR_ACTION_FLINCH);
            actor->behaviorPhase = 1;
            break;
        case 1:
            if (actor->actionPhase == ARMOR_PHASE_DONE)
                actor->behaviorPhase = ARMOR_PHASE_DONE;
            break;
    }
}

void Armor_BehaviorFlinchCritical(struct SceneCombatActor *actor)
{
    switch (actor->behaviorPhase) {
        case 0:
            ActorController_ForceAction(actor, ARMOR_ACTION_FLINCH_CRITICAL);
            actor->behaviorPhase = 1;
            break;
        case 1:
            if (actor->actionPhase == ARMOR_PHASE_DONE)
                actor->behaviorPhase = ARMOR_PHASE_DONE;
            break;
    }
}

/* ARMOR_BEHAVIOR_KNOCKED: never finishes by itself; the decision routine moves on. */
void Armor_BehaviorKnocked(struct SceneCombatActor *actor)
{
    if (actor->behaviorPhase == 0) {
        ActorController_ForceAction(actor, ARMOR_ACTION_FLINCH);
        actor->behaviorPhase = 1;
    }
}

/* Monster Book entry per enum ArmorKind. */
static const u8 sArmorBestiaryEntryByVariant[] = {0x34, 0x35, 0x3C, 0x3D, 0x3A, 0x3B, 0x36, 0x37,
                                                  0x38, 0x39, 0x40, 0x40, 0x3E, 0x3F, 0x3E, 0x3F};

void Player_AddExperience(s32);

void Bestiary_UnlockEntry(u32);

/* Experience, defeat counts, Monster Book, then defeatScript (keyword 'e') with the position,
 * the last hit's contact flags and the actor id; then the task ends. */
void Armor_FinalizeDefeat(struct SceneCombatActor *actor)
{
    s32 values[8];
    struct ScriptCallArguments args;
    if (!Engine_PauseBits(0x400) && !Armor_IsPlayerSlotActionBlocked()) {
        Player_AddExperience(actor->rewardId);
        EnemyDefeats_RecordTotals();
        EnemyDefeats_RecordType(0x100, &gGameState->defeats.armor);
        Bestiary_UnlockEntry(sArmorBestiaryEntryByVariant[actor->kind]);
        if (actor->defeatScript) {
            args.count = 8;
            args.values = values;
            values[0] = actor->body.position.x;
            values[1] = actor->body.position.y;
            values[2] = actor->body.position.z;
            values[3] = 0;
            values[4] = 0;
            values[5] = 0;
            values[6] = actor->lastContactFlags;
            values[7] = actor->actorId;
            Script_Call(actor->defeatScript, &args);
        }
    }
    Task_Kill(actor);
}

void Armor_BehaviorDefeat(struct SceneCombatActor *actor)
{
    switch (actor->behaviorPhase) {
        case 0:
            ActorController_ForceAction(actor, ARMOR_ACTION_FLINCH);
            actor->behaviorPhase = 1;
            break;
        case 1:
            if (actor->actionPhase == ARMOR_PHASE_DONE) {
                DirectionalActor_TryBeginState(actor, ARMOR_ACTION_DEFEAT);
                actor->behaviorPhase = 2;
            }
            break;
        case 2:
            if (actor->actionPhase == ARMOR_PHASE_DONE) {
                actor->behaviorPhase = ARMOR_PHASE_DONE;
                Armor_FinalizeDefeat(actor);
            }
            break;
    }
}
