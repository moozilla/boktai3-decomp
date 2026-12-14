#include "global.h"
#include "scene/collision/contact_collider.h"
#include "monsters/armor/armor_decision_ops.h"
#include "system/game_state/game_state.h"
#include "monsters/armor/scene_combat_colliders.h"

void ActorController_SetBehavior(void *, s32);
s32 Math_Atan2(s32, s32);

struct ArmorTimedActor {
    u8 unknown0[0x48];
    s16 x;
    u8 unknown4A[2];
    s16 z;
    u8 unknown4E[0x190 - 0x4E];
    struct ContactCollider body;
    struct ContactCollider attack;
    u8 pad238[0xB26 - 0x238];
    u16 savedB26;
    u8 unknownB28[0xB32 - 0xB28];
    u16 flags;
    u8 unknownB34[0xB38 - 0xB34];
    u8 type;
    u8 facing;
    u8 unknownB3A[0xB3C - 0xB3A];
    u8 behavior;
    u8 phase;
    u8 unknownB3E[0x1120 - 0xB3E];
    u8 decision;
    u8 fastMode;
    s16 attackCooldown;
    s16 secondaryCooldown;
    u16 collisionCooldown;
    u16 modeTimer;
    s16 transitionTimer;
    u16 field112C;
};

struct ArmorTarget {
    u8 unknown0[0x30];
    s16 x;
    u8 unknown32[2];
    s16 z;
};

// confidence=low: switches timed armor attack modes and selects aligned attacks.
void Armor_UpdateTimedAttackMode(void *arg0)
{
    struct ArmorTimedActor *a = arg0;
    s32 targetX, targetZ, actorX, actorZ;
    s32 gridX, gridZ, absoluteX, absZ, total;
    u8 *decision;
    s32 dir;
    struct ArmorTarget *target;

    if (a->attackCooldown > 0) {
        a->attackCooldown--;
    }
    if (a->transitionTimer > 0) {
        a->transitionTimer--;
        if (a->transitionTimer <= 0) {
            a->decision = 4;
            a->fastMode = 0;
            a->attackCooldown = 0x12C;
            a->savedB26 = a->field112C;
            a->modeTimer = 0;
            ContactCollider_ClearReactionFlags(&a->attack, 0x400008);
            ContactCollider_ClearReactionFlags(&a->body, 0x400008);
        }
    }
    if (a->secondaryCooldown > 0) {
        a->secondaryCooldown--;
    }

    if (a->phase != 0xFF && a->behavior != ARMOR_BEHAVIOR_APPROACH &&
        a->behavior != ARMOR_BEHAVIOR_APPROACH_TRAIL && a->behavior != ARMOR_BEHAVIOR_AXIS_CHASE &&
        a->behavior != ARMOR_BEHAVIOR_AXIS_CHASE_FAST) {
        return;
    }

    ARMOR_GET_RELATIVE_GRID(gridX, gridZ, absoluteX, absZ,
                            targetX = ((struct ArmorTarget *)gGameState)->x, actorX = a->x,
                            targetZ = ((struct ArmorTarget *)gGameState)->z, actorZ = a->z);

    if (a->flags & ARMOR_FLAG_ARMORED) {
        switch (a->decision) {
            case 0:
                if (absoluteX + absZ <= 4) {
                    if (a->fastMode)
                        ActorController_SetBehavior(a, ARMOR_BEHAVIOR_AXIS_CHASE_FAST);
                    else
                        ActorController_SetBehavior(a, ARMOR_BEHAVIOR_AXIS_CHASE);
                    a->decision = 1;
                    a->attackCooldown = 0x168;
                } else if (a->fastMode || a->secondaryCooldown <= 0)
                    ActorController_SetBehavior(a, ARMOR_BEHAVIOR_APPROACH_TRAIL);
                else
                    ActorController_SetBehavior(a, ARMOR_BEHAVIOR_APPROACH);
                return;
            case 1:
                if (a->behavior == ARMOR_BEHAVIOR_FACE_AND_SWING) {
                    ActorController_SetBehavior(a, ARMOR_BEHAVIOR_RETREAT);
                    return;
                }
                total = absoluteX + absZ;
                if (total > 5) {
                    if (a->fastMode || a->secondaryCooldown <= 0)
                        ActorController_SetBehavior(a, ARMOR_BEHAVIOR_APPROACH_TRAIL);
                    else
                        ActorController_SetBehavior(a, ARMOR_BEHAVIOR_APPROACH);
                    a->decision = 0;
                    return;
                }
                target = (struct ArmorTarget *)gGameState;
                dir = Math_Atan2(target->x - a->x, target->z - a->z);
                dir = (dir + 0x20) & 0xC0;
                if (a->facing == dir && total <= 1) {
                    ActorController_SetBehavior(a, ARMOR_BEHAVIOR_FACE_AND_SWING);
                    return;
                }
                if (a->attackCooldown <= 0 && (gridX == 0 || gridZ == 0)) {
                    if (a->fastMode) {
                        ActorController_SetBehavior(a, ARMOR_BEHAVIOR_FACE_RUN_AND_SLIDE);
                    } else {
                        ActorController_SetBehavior(a, ARMOR_BEHAVIOR_FACE_AND_RUN);
                    }
                    a->attackCooldown = 0x168;
                } else if (a->fastMode || a->secondaryCooldown <= 0)
                    ActorController_SetBehavior(a, ARMOR_BEHAVIOR_AXIS_CHASE_FAST);
                else
                    ActorController_SetBehavior(a, ARMOR_BEHAVIOR_AXIS_CHASE);
                return;
            case 2:
                ActorController_SetBehavior(a, ARMOR_BEHAVIOR_FACE_AND_SWING);
                a->decision = 1;
                a->attackCooldown = 0x168;
                return;
            case 3:
                if ((u8)(a->behavior - 10) > 1 && a->behavior != ARMOR_BEHAVIOR_GUARD_SLOW) {
                    ActorController_SetBehavior(a, ARMOR_BEHAVIOR_GUARD_HOLD);
                    return;
                }
                if (a->attackCooldown <= 0) {
                    ActorController_SetBehavior(a, ARMOR_BEHAVIOR_GUARD_SILENT);
                    a->decision = 0;
                    a->collisionCooldown = 0;
                } else {
                    if (a->fastMode) {
                        ActorController_SetBehavior(a, ARMOR_BEHAVIOR_GUARD_SILENT);
                        a->decision = 0;
                        a->collisionCooldown = 0;
                    }
                }
                return;
            case 4:
                if (a->attackCooldown <= 0) {
                    ActorController_SetBehavior(a, ARMOR_BEHAVIOR_APPROACH);
                    a->decision = 0;
                    a->fastMode = 0;
                    a->modeTimer = 0;
                    return;
                } else {
                    ActorController_SetBehavior(a, ARMOR_BEHAVIOR_STOP);
                    return;
                }
        }
        return;
    }

    if (a->type == 0xE) {
        ActorController_SetBehavior(a, ARMOR_BEHAVIOR_FORM_CHANGE);
        return;
    }
    decision = &a->decision;
    switch (*decision) {
        case 0:
            if (absoluteX + absZ <= 4) {
                if (a->fastMode)
                    ActorController_SetBehavior(a, ARMOR_BEHAVIOR_AXIS_CHASE_FAST);
                else
                    ActorController_SetBehavior(a, ARMOR_BEHAVIOR_AXIS_CHASE);
                a->decision = 1;
                a->attackCooldown = 0x168;
            } else if (a->fastMode || a->secondaryCooldown <= 0)
                ActorController_SetBehavior(a, ARMOR_BEHAVIOR_APPROACH_TRAIL);
            else
                ActorController_SetBehavior(a, ARMOR_BEHAVIOR_APPROACH);
            return;
        case 1:
            if (a->behavior == ARMOR_BEHAVIOR_FACE_AND_SWING) {
                ActorController_SetBehavior(a, ARMOR_BEHAVIOR_RETREAT);
                return;
            }
            total = absoluteX + absZ;
            if (total > 5) {
                if (a->fastMode || a->secondaryCooldown <= 0)
                    ActorController_SetBehavior(a, ARMOR_BEHAVIOR_APPROACH_TRAIL);
                else
                    ActorController_SetBehavior(a, ARMOR_BEHAVIOR_APPROACH);
                a->decision = 0;
                return;
            }
            dir = Math_Atan2(targetX - actorX, targetZ - actorZ);
            dir = (dir + 0x20) & 0xC0;
            if (a->facing == dir && total <= 1) {
                ActorController_SetBehavior(a, ARMOR_BEHAVIOR_FACE_AND_SWING);
                return;
            }
            if (a->attackCooldown <= 0 && (gridX == 0 || gridZ == 0)) {
                if (a->fastMode) {
                    ActorController_SetBehavior(a, ARMOR_BEHAVIOR_FACE_RUN_AND_SLIDE);
                } else {
                    ActorController_SetBehavior(a, ARMOR_BEHAVIOR_FACE_AND_RUN);
                }
                a->attackCooldown = 0x168;
            } else if (a->fastMode || a->secondaryCooldown <= 0)
                ActorController_SetBehavior(a, ARMOR_BEHAVIOR_AXIS_CHASE_FAST);
            else
                ActorController_SetBehavior(a, ARMOR_BEHAVIOR_AXIS_CHASE);
            return;
        case 2:
            ActorController_SetBehavior(a, ARMOR_BEHAVIOR_FACE_AND_SWING);
            *decision = 1;
            a->attackCooldown = 0x168;
            return;
        case 4:
            if (a->attackCooldown <= 0) {
                ActorController_SetBehavior(a, ARMOR_BEHAVIOR_APPROACH);
                *decision = 0;
                a->fastMode = 0;
                a->modeTimer = 0;
                return;
            } else {
                ActorController_SetBehavior(a, ARMOR_BEHAVIOR_STOP);
                return;
            }
    }
}
