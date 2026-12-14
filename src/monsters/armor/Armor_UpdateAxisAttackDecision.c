#include "monsters/armor/armor_ai.h"
#include "global.h"
#include "monsters/armor/armor_part_queue.h"
#include "system/game_state/game_state.h"
#include "scene/actor/scene_actor_components.h"
#include "scene/collision/contact_collider.h"

struct ArmorDecisionActor {
    u8 pad0[0x18];
    u16 taskFlags;
    u8 pad1A[0x3C - 0x1A];
    struct SceneActorBody body;
    u8 pad84[0x28C - 0x84];
    struct ContactCollider collision;
    u8 pad2E0[0xB32 - 0x2E0];
    u16 flags;
    u8 padb34[4];
    u8 type;
    u8 facing;
    u8 padb3a[2];
    u8 behavior, phase;
    u8 padB3E[0xB58 - 0xB3E];
    struct ArmorLaunchGroup sequence;
    u8 decision, fastMode;
    s16 attackCooldown, secondaryCooldown, collisionCooldown;
};

void ActorController_SetBehavior(void *, s32);
void ActorController_SetBehaviorIfFinished(void *, s32);
s32 Armor_IsSequenceIncomplete(void *);

#define ARMOR_BRANCH_FACING_Z(actor, delta, aligned, unaligned)                                    \
    do {                                                                                           \
        if ((delta) < 0) {                                                                         \
            if ((actor)->facing == 192)                                                            \
                goto aligned;                                                                      \
        } else if ((actor)->facing == 64)                                                          \
            goto aligned;                                                                          \
        goto unaligned;                                                                            \
    } while (0)

#define ARMOR_ABSOLUTE_COMPONENT(magnitude, value)                                                 \
    do {                                                                                           \
        if ((value) < 0)                                                                           \
            (magnitude) = -(value);                                                                \
    } while (0)

#define ARMOR_BRANCH_OUTSIDE_GRID(magnitude, maximum, label)                                       \
    do {                                                                                           \
        if ((magnitude) > (maximum))                                                               \
            goto label;                                                                            \
    } while (0)

static inline void Armor_MarkAttack(u8 *decision)
{
    *decision = 1;
}

/* Choose the Armor behavior from the player's direction and grid distance. */
void Armor_UpdateAxisAttackDecision(struct ArmorDecisionActor *p)
{
    u32 mode;
    s32 dx;
    s32 dy;
    s32 zDelta;
    s32 ax;
    s32 ay;
    s32 az;

    if (p->attackCooldown > 0)
        --p->attackCooldown;
    if ((p->phase != 255) && (p->behavior != ARMOR_BEHAVIOR_APPROACH_SLOW))
        return;
    dx = gGameState->positionX - p->body.position.x;
    dy = gGameState->positionY - p->body.position.y;
    zDelta = gGameState->positionZ - p->body.position.z;
    dx = (dx + 128) >> 8;
    zDelta = (zDelta + 128) >> 8;
    ax = dx;
    ay = dy;
    az = zDelta;
    if (dx < 0)
        ax = -dx;
    if (dy < 0)
        ay = -dy;
    ARMOR_ABSOLUTE_COMPONENT(az, zDelta);
    mode = p->flags & ARMOR_FLAG_ARMORED;
    if (mode) {
        u8 *decision = &p->decision;
        switch (*decision) {
            case 0:
                if (p->flags & ARMOR_FLAG_GUARDING) {
                    ActorController_SetBehavior(p, ARMOR_BEHAVIOR_GUARD_SILENT);
                    break;
                }
                if ((p->behavior != ARMOR_BEHAVIOR_APPROACH_SLOW) || (!(p->taskFlags & 4))) {
                    ActorController_SetBehaviorIfFinished(p, ARMOR_BEHAVIOR_APPROACH_SLOW);
                    break;
                }
                if (dx == 0) {
                    ARMOR_BRANCH_FACING_Z(p, zDelta, aligned0, idle);
                aligned0:
                    if ((ay <= 127) && (az <= 1)) {
                        Armor_MarkAttack(&p->decision);
                        ActorController_SetBehavior(p, ARMOR_BEHAVIOR_FACE_AND_SWING);
                        return;
                    }
                    ARMOR_BRANCH_OUTSIDE_GRID(az, 3, idle);
                    p->decision = 1;
                    ActorController_SetBehavior(p, ARMOR_BEHAVIOR_GUARD);
                    return;
                } else if (zDelta == 0) {
                    if (dx < 0) {
                        if (p->facing == 128)
                            goto aligned1;
                    } else if (p->facing == 0)
                        goto aligned1;
                    {
                        ActorController_SetBehaviorIfFinished(p, ARMOR_BEHAVIOR_APPROACH_SLOW);
                        break;
                    }
                aligned1:
                    if ((ay <= 127) && (ax <= 1)) {
                        p->decision = 1;
                        {
                            ActorController_SetBehavior(p, ARMOR_BEHAVIOR_FACE_AND_SWING);
                            break;
                        }
                    }
                    if (ax > 3) {
                        ActorController_SetBehaviorIfFinished(p, ARMOR_BEHAVIOR_APPROACH_SLOW);
                        break;
                    }
                } else
                    goto idle;
                p->decision = 1;
                ActorController_SetBehavior(p, ARMOR_BEHAVIOR_GUARD);
                break;

            case 1:
                if (p->behavior == ARMOR_BEHAVIOR_FACE_AND_SWING) {
                    ActorController_SetBehavior(p, ARMOR_BEHAVIOR_FACE_AND_SLAM);
                    break;
                }
                if ((p->behavior == ARMOR_BEHAVIOR_GLIDE) && (!((u16)(p->taskFlags & 4))))
                    *decision = 0;
                if (dx == 0) {
                    ARMOR_BRANCH_FACING_Z(p, zDelta, aligned2, reset);
                aligned2:
                    if ((ay <= 127) && (az <= 1))
                        goto attack;
                } else if (zDelta == 0) {
                    if (dx < 0) {
                        if (p->facing == 128)
                            goto aligned3;
                    } else if (p->facing == 0)
                        goto aligned3;
                    goto reset;
                aligned3:
                    if ((ay <= 127) && (ax <= 1)) {
                        ActorController_SetBehavior(p, ARMOR_BEHAVIOR_FACE_AND_SWING);
                        break;
                    }
                } else
                    goto reset;
                ActorController_SetBehaviorIfFinished(p, ARMOR_BEHAVIOR_GLIDE);
                break;

            case 2:
                if ((u8)(p->behavior - 10) > 1 && p->behavior != ARMOR_BEHAVIOR_GUARD_SLOW)
                    ActorController_SetBehavior(p, ARMOR_BEHAVIOR_GUARD);
                if (p->attackCooldown > 0)
                    break;
                if (dx == 0)
                    p->decision = 1;
                else if (zDelta == 0)
                    p->decision = 1;
                else {
                reset:
                    p->decision = 0;
                }
                break;

            case 16:
                ActorController_SetBehavior(p, ARMOR_BEHAVIOR_DEFEAT_BREAK_APART);
                break;
        }
    } else {
        u8 *decision = &p->decision;
        switch (*decision) {
            case 0:
                if (p->behavior == ARMOR_BEHAVIOR_FACE_AND_SWING) {
                    ActorController_SetBehavior(p, ARMOR_BEHAVIOR_FACE_AND_SLAM);
                    break;
                }
                if (ay <= 127) {
                    if (dx == 0) {
                        if (az > 1)
                            goto far;
                    } else if (zDelta != 0 || ax > 1)
                        goto far;
                attack:
                    ActorController_SetBehavior(p, ARMOR_BEHAVIOR_FACE_AND_SWING);
                    break;
                }
            far:
                if (++p->collisionCooldown > 300 && Armor_IsSequenceIncomplete(&p->sequence)) {
                    ActorController_SetBehavior(p, ARMOR_BEHAVIOR_DROP_PARTS);
                    p->collisionCooldown = 0;
                    break;
                }
            idle:
                ActorController_SetBehaviorIfFinished(p, ARMOR_BEHAVIOR_APPROACH_SLOW);
                break;

            case 1:
                if (p->attackCooldown <= 0) {
                    ActorController_SetBehavior(p, ARMOR_BEHAVIOR_FACE_DOWN);
                    *decision = mode;
                    p->secondaryCooldown = mode;
                    p->collisionCooldown = mode;
                } else
                    ActorController_SetBehaviorIfFinished(p, ARMOR_BEHAVIOR_SPIN);
                break;

            case 2:
                ActorController_SetBehaviorIfFinished(p, ARMOR_BEHAVIOR_CHARGE);
                *decision = mode;
                p->secondaryCooldown = mode;
                p->collisionCooldown = mode;
                break;

            case 16:
                ActorController_SetBehavior(p, ARMOR_BEHAVIOR_DEFEAT_BREAK_APART);
                break;
        }
    }
}
