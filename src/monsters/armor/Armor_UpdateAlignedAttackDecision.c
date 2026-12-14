#include "monsters/armor/armor_ai.h"
#include "system/game_state/game_state.h"
#include "global.h"
#include "monsters/armor/armor_decision_ops.h"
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

// confidence=low: selects attacks when player and armor share a horizontal grid axis.
void Armor_UpdateAlignedAttackDecision(struct ArmorDecisionActor *p)
{
    s32 dx;
    s32 dy;
    s32 dz;
    s32 ax;
    s32 ay;
    s32 az;
    if (p->attackCooldown > 0)
        --p->attackCooldown;
    if ((p->phase != 255) && (p->behavior != ARMOR_BEHAVIOR_APPROACH_SLOW))
        return;
    ARMOR_ALIGNED_GRID(dx, dy, dz, ax, ay, az, gGameState, p);
    if (p->flags & ARMOR_FLAG_ARMORED) {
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
                    if (dz < 0) {
                        if (p->facing == 192)
                            goto aligned0;
                    } else if (p->facing == 64)
                        goto aligned0;
                    {
                        ActorController_SetBehaviorIfFinished(p, ARMOR_BEHAVIOR_APPROACH_SLOW);

                        break;
                    }
                aligned0:
                    if ((ay <= 127) && (az <= 1)) {
                        p->decision = 1;
                        ActorController_SetBehavior(p, ARMOR_BEHAVIOR_FACE_AND_SWING);
                        break;
                    }
                    if (az > 3) {
                        ActorController_SetBehaviorIfFinished(p, ARMOR_BEHAVIOR_APPROACH_SLOW);

                        break;
                    }
                    p->decision = 1;
                    ActorController_SetBehavior(p, ARMOR_BEHAVIOR_GUARD);
                    break;
                } else if (dz == 0) {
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
                        ActorController_SetBehavior(p, ARMOR_BEHAVIOR_FACE_AND_SWING);
                        break;
                    }
                    if (ax > 3) {
                        ActorController_SetBehaviorIfFinished(p, ARMOR_BEHAVIOR_APPROACH_SLOW);

                        break;
                    }
                } else {
                    ActorController_SetBehaviorIfFinished(p, ARMOR_BEHAVIOR_APPROACH_SLOW);

                    break;
                }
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
                    if (dz < 0) {
                        if (p->facing == 192)
                            goto aligned2;
                    } else if (p->facing == 64)
                        goto aligned2;
                    goto reset;
                aligned2:
                    if ((ay <= 127) && (az <= 1))
                        goto attack2;
                } else if (dz == 0) {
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
                if ((((u8)(p->behavior - 10)) > 1) && (p->behavior != ARMOR_BEHAVIOR_GUARD_SLOW))
                    ActorController_SetBehavior(p, ARMOR_BEHAVIOR_GUARD);
                if (p->attackCooldown > 0)
                    break;
                if (dx == 0)
                    p->decision = 1;
                else if (dz == 0)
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
                        if (az <= 1) {
                        attack2:
                            ActorController_SetBehavior(p, ARMOR_BEHAVIOR_FACE_AND_SWING);
                            break;
                        }
                    } else if (dz == 0 && ax <= 1) {
                        ActorController_SetBehavior(p, ARMOR_BEHAVIOR_FACE_AND_SWING);
                        break;
                    }
                }
                if (((++p->collisionCooldown) > 300) &&
                    Armor_IsSequenceIncomplete(((u8 *)p) + 0xb58)) {
                    ActorController_SetBehavior(p, ARMOR_BEHAVIOR_DROP_PARTS);
                    p->collisionCooldown = 0;
                    break;
                }
                ActorController_SetBehaviorIfFinished(p, ARMOR_BEHAVIOR_APPROACH_SLOW);

                break;

            case 1:
                if (p->attackCooldown <= 0) {
                    ActorController_SetBehavior(p, ARMOR_BEHAVIOR_FACE_DOWN);
                    *decision = 0;
                    p->secondaryCooldown = 0;
                    p->collisionCooldown = 0;
                } else
                    ActorController_SetBehaviorIfFinished(p, ARMOR_BEHAVIOR_SPIN);
                break;

            case 2:
                ActorController_SetBehaviorIfFinished(p, ARMOR_BEHAVIOR_CHARGE);
                *decision = 0;
                p->secondaryCooldown = 0;
                p->collisionCooldown = 0;
                break;

            case 16:
                ActorController_SetBehavior(p, ARMOR_BEHAVIOR_DEFEAT_BREAK_APART);
                break;
        }
    }
}
