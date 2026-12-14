#include "monsters/armor/armor_ai.h"
#include "system/game_state/game_state.h"
#include "global.h"
#include "engine/engine_globals.h"
struct ArmorDecisionActor {
    u8 pad0[0x18];
    u16 taskFlags;
    u8 pad1a[0x48 - 0x1a];
    s16 x, y, z;
    u8 pad4e[0x28c - 0x4e];
    struct {
        u8 pad[6];
        s16 flags;
    } collision;
    u8 pad294[0xb32 - 0x294];
    u16 flags;
    u8 padb34[4];
    u8 type;
    u8 facing;
    u8 padb3a[2];
    u8 behavior, phase;
    u8 padb3e[0x1120 - 0xb3e];
    u8 decision, fastMode;
    s16 attackCooldown, secondaryCooldown, collisionCooldown, modeTimer, timer112a;
    u16 savedB26, savedB28;
    s16 timer1130;
};
void ActorController_SetBehavior(void *, s32);
void ActorController_SetBehaviorIfFinished(void *, s32);
s32 Armor_IsSequenceIncomplete(void *);
s32 Math_Atan2(s32, s32);
// confidence=low: coordinates approach, aligned strike and recovery decisions.
void Armor_SelectTimedAttack(struct ArmorDecisionActor *p)
{
    s32 dx, dy, dz, ax, ay, az;
    u32 mode;
    u8 *decision;
    if (p->attackCooldown > 0)
        --p->attackCooldown;
    if (p->phase != 255 && p->behavior != ARMOR_BEHAVIOR_APPROACH &&
        p->behavior != ARMOR_BEHAVIOR_APPROACH_FAST)
        return;
    dx = gGameState->positionX - p->x;
    dy = gGameState->positionY - p->y;
    dz = gGameState->positionZ - p->z;
    dx = (dx + 128) >> 8;
    dz = (dz + 128) >> 8;
    ax = dx;
    ay = dy;
    az = dz;
    if (dx < 0)
        ax = -dx;
    if (dy < 0)
        ay = -dy;
    if (dz < 0)
        az = -dz;
    mode = p->flags & ARMOR_FLAG_ARMORED;
    if (mode) {
        decision = &p->decision;
        switch (*decision) {
            case 0:
                if (p->flags & ARMOR_FLAG_GUARDING) {
                    ActorController_SetBehavior(p, ARMOR_BEHAVIOR_GUARD_SILENT);
                    break;
                }
                if (ay > 127) {
                    ActorController_SetBehaviorIfFinished(p, ARMOR_BEHAVIOR_APPROACH);
                    break;
                }
                if (dx == 0) {
                    if (az > 1)
                        goto far;
                } else {
                    if (dz != 0 || ax > 1) {
                        ActorController_SetBehaviorIfFinished(p, ARMOR_BEHAVIOR_APPROACH);
                        break;
                    }
                }
                ActorController_SetBehavior(p, ARMOR_BEHAVIOR_FACE_AND_SLAM);
                break;
            far:
                ActorController_SetBehaviorIfFinished(p, ARMOR_BEHAVIOR_APPROACH);
                break;

            case 1:
                if (p->attackCooldown <= 0) {
                    *decision = 0;
                    break;
                }
                if (p->behavior == ARMOR_BEHAVIOR_GLIDE && !(u16)(p->taskFlags & 4)) {
                    *decision = 0;
                    break;
                }
                if (dx == 0) {
                    if (dz < 0) {
                        if (p->facing == 192)
                            goto aligned;
                    } else if (p->facing == 64)
                        goto aligned;
                    p->decision = 0;
                } else if (dz == 0) {
                    if (dx < 0) {
                        if (p->facing == 128)
                            goto aligned;
                    } else if (p->facing == 0)
                        goto aligned;
                    p->decision = 0;
                } else
                    p->decision = 0;
                break;
            aligned:
                if ((u8)(p->behavior - 10) > 1 && p->behavior != ARMOR_BEHAVIOR_GUARD_SLOW &&
                    p->behavior != ARMOR_BEHAVIOR_GLIDE) {
                    ActorController_SetBehavior(p, ARMOR_BEHAVIOR_GUARD);
                    break;
                }
                if (p->behavior == ARMOR_BEHAVIOR_GUARD_HOLD && (ax > 1 || az > 1))
                    ActorController_SetBehavior(p, ARMOR_BEHAVIOR_GLIDE);
                break;
            case 2:
                if (p->attackCooldown <= 0) {
                    ActorController_SetBehavior(p, ARMOR_BEHAVIOR_FACE_DOWN);
                    *decision = 0;
                } else
                    goto wait;
                break;
        }
    } else {
        decision = &p->decision;
        switch (*decision) {
            case 0:
                if (ay <= 127) {
                    if (dx == 0) {
                        if (az <= 1) {
                            ActorController_SetBehavior(p, ARMOR_BEHAVIOR_FACE_AND_SWING);
                            *decision = 1;
                            break;
                        }
                    } else if (dz == 0) {
                        if (ax <= 1) {
                            ActorController_SetBehavior(p, ARMOR_BEHAVIOR_FACE_AND_SWING);
                            *decision = 1;
                            break;
                        }
                    }
                }
                ActorController_SetBehaviorIfFinished(p, ARMOR_BEHAVIOR_APPROACH_FAST);
                break;
            case 1:
                if (ay <= 127) {
                    if (dx == 0) {
                        if (dz < 0 && p->facing == 192) {
                            ActorController_SetBehavior(p, ARMOR_BEHAVIOR_FACE_AND_SLAM_FORWARD);
                            *decision = mode;
                            break;
                        }
                        if (p->facing == 64) {
                            ActorController_SetBehavior(p, ARMOR_BEHAVIOR_FACE_AND_SLAM_FORWARD);
                            p->decision = 0;
                            break;
                        }
                    } else if (dz == 0) {
                        if (dx < 0 && p->facing == 128) {
                            ActorController_SetBehavior(p, ARMOR_BEHAVIOR_FACE_AND_SLAM_FORWARD);
                            *decision = mode;
                            break;
                        }
                        if (p->facing == 0) {
                            ActorController_SetBehavior(p, ARMOR_BEHAVIOR_FACE_AND_SLAM_FORWARD);
                            p->decision = 0;
                            break;
                        }
                    }
                }
                ActorController_SetBehavior(p, ARMOR_BEHAVIOR_SPIN);
                p->decision = 2;
                p->attackCooldown = 90;
                break;
            case 2:
                if (p->attackCooldown <= 0) {
                    ActorController_SetBehavior(p, ARMOR_BEHAVIOR_FACE_DOWN);
                    *decision = mode;
                } else {
                wait:
                    ActorController_SetBehaviorIfFinished(p, ARMOR_BEHAVIOR_SPIN);
                }
                break;
            case 3:
                if (p->behavior == ARMOR_BEHAVIOR_FACE_AND_RUN)
                    *decision = mode;
                else
                    ActorController_SetBehavior(p, ARMOR_BEHAVIOR_FACE_AND_RUN);
                break;
        }
    }
    return;
}
