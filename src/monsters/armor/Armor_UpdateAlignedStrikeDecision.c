#include "monsters/armor/armor_ai.h"
#include "system/game_state/game_state.h"
#include "global.h"
#include "monsters/armor/armor_part_queue.h"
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
    u8 padb3e[0xb58 - 0xb3e];
    struct ArmorLaunchGroup sequence;
    u8 decision, fastMode;
    s16 attackCooldown, secondaryCooldown, sequenceTimer, modeTimer, timer112a;
    u16 savedB26, savedB28;
    s16 timer1130;
};
void ActorController_SetBehavior(void *, s32);
void ActorController_SetBehaviorIfFinished(void *, s32);
s32 Armor_IsSequenceIncomplete(void *);
// Tentative field meanings: aligned strike and recovery decisions.
void Armor_UpdateAlignedStrikeDecision(struct ArmorDecisionActor *actor)
{
    s32 deltaX;
    s32 deltaY;
    s32 deltaZ;
    s32 absX;
    s32 absY;
    s32 absZ;
    u32 flag;
    if (actor->attackCooldown > 0)
        --actor->attackCooldown;
    if ((((actor->phase != 255) && (actor->behavior != ARMOR_BEHAVIOR_APPROACH_SLOW)) &&
         (actor->behavior != ARMOR_BEHAVIOR_APPROACH)) &&
        (actor->behavior != ARMOR_BEHAVIOR_APPROACH_FAST))
        return;
    ARMOR_ALIGNED_GRID(deltaX, deltaY, deltaZ, absX, absY, absZ, gGameState, actor);
    flag = actor->flags & ARMOR_FLAG_ARMORED;
    if (flag) {
        switch (actor->decision) {
            case 0:
                if (actor->behavior == ARMOR_BEHAVIOR_FACE_AND_SWING) {
                    ActorController_SetBehavior(actor, ARMOR_BEHAVIOR_FACE_AND_SLAM);
                    break;
                }
                if (absY <= 127) {
                    if (deltaX == 0) {
                        if (absZ > 1)
                            goto approach;
                        {
                            ActorController_SetBehavior(actor, ARMOR_BEHAVIOR_FACE_AND_SWING);
                            return;
                        }
                    } else if (deltaZ == 0) {
                        if (absX <= 1) {
                            ActorController_SetBehavior(actor, ARMOR_BEHAVIOR_FACE_AND_SWING);
                            return;
                        }
                    }
                }
            approach:
                if (((++actor->sequenceTimer) > 300) &&
                    Armor_IsSequenceIncomplete(&actor->sequence)) {
                    ActorController_SetBehavior(actor, ARMOR_BEHAVIOR_DROP_PARTS);
                    actor->sequenceTimer = 0;
                    break;
                }
                ActorController_SetBehaviorIfFinished(actor, ARMOR_BEHAVIOR_APPROACH_SLOW);
                break;

            case 1:
                if (actor->attackCooldown <= 0) {
                    ActorController_SetBehavior(actor, ARMOR_BEHAVIOR_FACE_DOWN);
                    actor->decision = 0;
                    actor->secondaryCooldown = 0;
                    actor->sequenceTimer = 0;
                } else
                    goto wait;
                break;

            case 2:
                ActorController_SetBehaviorIfFinished(actor, ARMOR_BEHAVIOR_CHARGE);
                actor->decision = 0;
                actor->secondaryCooldown = 0;
                actor->sequenceTimer = 0;
                break;
        }

    } else {
        switch (actor->decision) {
            case 0:
                if (absY <= 127) {
                    if (deltaX == 0) {
                        if (absZ <= 1) {
                            ActorController_SetBehavior(actor, ARMOR_BEHAVIOR_FACE_AND_SWING);
                            actor->decision = 1;
                            break;
                        }
                    } else if (deltaZ == 0) {
                        if (absX <= 1) {
                            ActorController_SetBehavior(actor, ARMOR_BEHAVIOR_FACE_AND_SWING);
                            actor->decision = 1;
                            break;
                        }
                    }
                }
                ActorController_SetBehaviorIfFinished(actor, ARMOR_BEHAVIOR_APPROACH_FAST);
                break;

            case 1:
                if (absY <= 127) {
                    if (deltaX == 0) {
                        if ((deltaZ < 0) && (actor->facing == 192)) {
                            ActorController_SetBehavior(actor,
                                                        ARMOR_BEHAVIOR_FACE_AND_SLAM_FORWARD);
                            actor->decision = flag;
                            return;
                        }
                        if (actor->facing == 64) {
                            ActorController_SetBehavior(actor,
                                                        ARMOR_BEHAVIOR_FACE_AND_SLAM_FORWARD);
                            actor->decision = 0;
                            break;
                        }
                    } else if (deltaZ == 0) {
                        if ((deltaX < 0) && (actor->facing == 128)) {
                            ActorController_SetBehavior(actor,
                                                        ARMOR_BEHAVIOR_FACE_AND_SLAM_FORWARD);
                            actor->decision = flag;
                            break;
                        }
                        if (actor->facing == 0) {
                            ActorController_SetBehavior(actor,
                                                        ARMOR_BEHAVIOR_FACE_AND_SLAM_FORWARD);
                            actor->decision = 0;
                            break;
                        }
                    }
                }
                ActorController_SetBehavior(actor, ARMOR_BEHAVIOR_SPIN);
                actor->decision = 2;
                actor->attackCooldown = 90;
                break;

            case 2:
                if (actor->attackCooldown <= 0) {
                    ActorController_SetBehavior(actor, ARMOR_BEHAVIOR_FACE_DOWN);
                    actor->decision = flag;
                } else {
                wait:
                    ActorController_SetBehaviorIfFinished(actor, ARMOR_BEHAVIOR_SPIN);
                }
                break;

            case 3:
                if (actor->behavior == ARMOR_BEHAVIOR_FACE_AND_RUN)
                    actor->decision = flag;
                else
                    ActorController_SetBehavior(actor, ARMOR_BEHAVIOR_FACE_AND_RUN);
                break;
        }
    }
    return;
}
