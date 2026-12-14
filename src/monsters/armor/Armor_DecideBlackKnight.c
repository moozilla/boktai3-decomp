#include "monsters/armor/armor_ai.h"
#include "global.h"
#include "monsters/armor/armor_part_queue.h"
#include "system/game_state/game_state.h"
#include "engine/engine.h"
#include "engine/ram.h"
#include "scene/actor/scene_actor_components.h"
#include "scene/collision/contact_collider.h"
#include "monsters/armor/armor_decision_ops.h"

struct ArmorDecisionActor {
    u8 task[0x18];
    u16 taskFlags;
    u8 unknown1A[0x3C - 0x1A];
    struct SceneActorBody body;
    u8 unknown84[0x28C - 0x84];
    struct ContactCollider collision;
    u8 unknown2E0[0xB32 - 0x2E0];
    u16 flags;
    u8 unknownB34[4];
    u8 type, facing;
    u8 unknownB3A[2];
    u8 behavior, phase;
    u8 unknownB3E[0xB58 - 0xB3E];
    struct ArmorLaunchGroup sequence;
    u8 decision, fastMode;
    u16 attackCooldown, secondaryCooldown, collisionCooldown, modeTimer;
};
void ActorController_SetBehavior(void *, s32);
s32 Armor_IsSequenceIncomplete(void *);
s32 Math_Atan2(s32, s32);

static inline void Armor_SetCollision(struct ContactCollider *collision)
{
    collision->flags |= 4;
}
static inline u16 Armor_NextRandom(void)
{
    u32 offset;
    gRandomIndex = (gRandomIndex + 1) & 1023;
    offset = gRandomIndex * sizeof(u16);
    return *(const u16 *)(offset + RANDOM_TABLE_ADDR);
}

static inline u8 Armor_FacingValue(struct ArmorDecisionActor *actor)
{
    return actor->facing;
}

// Selects axis attacks and recovery behavior while updating the current mode timers.
void Armor_DecideBlackKnight(struct ArmorDecisionActor *p)
{
    s32 playerX, actorX, playerZ;
    s32 dx, dz, absX, absZ, distance, direction;
    u32 mode;
    u16 timer;
    timer = p->attackCooldown;
    if ((s16)timer > 0) {
        p->attackCooldown = timer - 1;
        if (p->fastMode)
            p->attackCooldown = timer - 2;
    }
    timer = p->collisionCooldown;
    if ((s16)timer > 0) {
        p->collisionCooldown = timer - 1;
        if (p->fastMode)
            p->collisionCooldown = timer - 2;
        if ((s16)p->collisionCooldown > 0)
            goto setCollision;
    }
    if (p->flags & ARMOR_FLAG_ARMORED)
        ContactCollider_ClearFlags(&p->collision, CONTACT_COLLIDER_DISABLED);
    else {
    setCollision:
        Armor_SetCollision(&p->collision);
    }
    if ((s16)--p->modeTimer <= 0) {
        u32 flag = p->flags & ARMOR_FLAG_ARMORED;
        if (flag) {
            p->fastMode = !p->fastMode;
            p->modeTimer = 300;
        } else
            p->modeTimer = flag;
    }
    {
        u32 flag = p->flags & ARMOR_FLAG_ARMORED;
        if (!flag)
            p->fastMode = flag;
    }
    if (p->phase != 255 && p->behavior != ARMOR_BEHAVIOR_APPROACH_FAST &&
        p->behavior != ARMOR_BEHAVIOR_APPROACH_FASTER &&
        p->behavior != ARMOR_BEHAVIOR_CIRCLE_FAST && p->behavior != ARMOR_BEHAVIOR_CIRCLE_FASTER &&
        p->behavior != ARMOR_BEHAVIOR_APPROACH && p->behavior != ARMOR_BEHAVIOR_AXIS_CHASE)
        return;
    playerX = gGameState->positionX;
    actorX = p->body.position.x;
    dx = playerX - actorX;
    playerZ = gGameState->positionZ;
    dz = playerZ - p->body.position.z;
    dx = (dx + 128) >> 8;
    dz = (dz + 128) >> 8;
    absX = dx;
    absZ = dz;
    ARMOR_ABSOLUTE_COMPONENT(absX, dx);
    ARMOR_ABSOLUTE_COMPONENT(absZ, dz);
    mode = p->flags & ARMOR_FLAG_ARMORED;
    if (mode) {
        switch (p->decision) {
            case 0:
                if (absX + absZ <= 3) {
                    if (p->fastMode)
                        ActorController_SetBehavior(p, ARMOR_BEHAVIOR_CIRCLE_FASTER);
                    else
                        ActorController_SetBehavior(p, ARMOR_BEHAVIOR_CIRCLE_FAST);
                    p->decision = 1;
                    p->attackCooldown = 180;
                } else if (Armor_IsSequenceIncomplete(&p->sequence))
                    ActorController_SetBehavior(p, ARMOR_BEHAVIOR_LAUNCH_PARTS);
                else if (p->fastMode)
                    ActorController_SetBehavior(p, ARMOR_BEHAVIOR_APPROACH_FASTER);
                else
                    ActorController_SetBehavior(p, ARMOR_BEHAVIOR_APPROACH_FAST);
                break;
            case 1:
                if (p->behavior == ARMOR_BEHAVIOR_FACE_AND_SWING) {
                    ActorController_SetBehavior(p, ARMOR_BEHAVIOR_RETREAT);
                    break;
                }
                distance = absX + absZ;
                if (distance > 4) {
                    if (p->fastMode)
                        ActorController_SetBehavior(p, ARMOR_BEHAVIOR_APPROACH_FASTER);
                    else
                        ActorController_SetBehavior(p, ARMOR_BEHAVIOR_APPROACH_FAST);
                    p->decision = 0;
                    break;
                }
                direction = Math_Atan2(playerX - actorX, playerZ - p->body.position.z);
                direction = (direction + 32) & 192;
                if (Armor_FacingValue(p) == direction && distance <= 1) {
                    ActorController_SetBehavior(p, ARMOR_BEHAVIOR_FACE_AND_SWING);
                    break;
                }
                if ((s16)p->attackCooldown <= 0) {
                    if (dx == 0) {
                        ARMOR_BRANCH_FACING_AXIS(p, dz, 192, 64, alignedZ, approach);
                    alignedZ:
                        if (Armor_NextRandom() & 4)
                            goto spin;
                        goto swing;
                    } else if (dz == 0) {
                        ARMOR_BRANCH_FACING_AXIS(p, dx, 128, 0, alignedX, approach);
                    alignedX:
                        if (Armor_NextRandom() & 4) {
                        spin:
                            ActorController_SetBehavior(p, ARMOR_BEHAVIOR_FACE_RUN_AND_SLIDE);
                        } else {
                        swing:
                            ActorController_SetBehavior(p, ARMOR_BEHAVIOR_FACE_AND_RUN);
                        }
                        break;
                    }
                }
            approach:
                if (p->fastMode)
                    ActorController_SetBehavior(p, ARMOR_BEHAVIOR_CIRCLE_FASTER);
                else
                    ActorController_SetBehavior(p, ARMOR_BEHAVIOR_CIRCLE_FAST);
                break;
            case 2:
                if (p->behavior == ARMOR_BEHAVIOR_FLINCH) {
                    ActorController_SetBehavior(p, ARMOR_BEHAVIOR_FACE_AND_SWING);
                    break;
                }
                if (p->fastMode)
                    ActorController_SetBehavior(p, ARMOR_BEHAVIOR_CIRCLE_FASTER);
                else
                    ActorController_SetBehavior(p, ARMOR_BEHAVIOR_CIRCLE_FAST);
                p->decision = 1;
                p->attackCooldown = 180;
                break;
        }
    } else {
        switch (p->decision) {
            case 0:
                if (absX + absZ <= 4) {
                    ActorController_SetBehavior(p, ARMOR_BEHAVIOR_AXIS_CHASE);
                    p->decision = 1;
                    p->attackCooldown = 360;
                } else
                    ActorController_SetBehavior(p, ARMOR_BEHAVIOR_APPROACH);
                break;
            case 1:
                if (p->behavior == ARMOR_BEHAVIOR_FACE_AND_SWING) {
                    ActorController_SetBehavior(p, ARMOR_BEHAVIOR_RETREAT);
                    break;
                }
                direction = Math_Atan2(playerX - actorX, playerZ - p->body.position.z);
                direction = (direction + 32) & 192;
                if (Armor_FacingValue(p) == direction) {
                    s32 alignedDistance = absX + absZ;
                    if (alignedDistance > 5) {
                        ActorController_SetBehavior(p, ARMOR_BEHAVIOR_PROJECTILE_PAIR);
                        p->decision = mode;
                        break;
                    }
                    if (alignedDistance <= 1) {
                        ActorController_SetBehavior(p, ARMOR_BEHAVIOR_FACE_AND_SWING);
                        break;
                    }
                }
                if ((s16)p->attackCooldown > 0) {
                    ActorController_SetBehavior(p, ARMOR_BEHAVIOR_AXIS_CHASE);
                    break;
                }
                if (dx) {
                    if (dz)
                        goto axisApproach;
                }
                ActorController_SetBehavior(p, ARMOR_BEHAVIOR_FACE_RUN_AND_SLIDE);
                p->attackCooldown = 360;
                break;
            axisApproach:
                ActorController_SetBehavior(p, ARMOR_BEHAVIOR_AXIS_CHASE);
                break;
            case 2:
                ActorController_SetBehavior(p, ARMOR_BEHAVIOR_FACE_AND_SWING);
                p->decision = 1;
                p->attackCooldown = 360;
                break;
        }
    }
}
