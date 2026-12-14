#include "global.h"
#include "scene/collision/contact_collider.h"
#include "monsters/armor/armor_decision_ops.h"
#include "system/game_state/game_state.h"
#include "monsters/armor/scene_combat_colliders.h"

void ActorController_SetBehavior(void *, s32);
s32 Math_Atan2(s32, s32);

struct ArmorFacingActor {
    u8 unknown0[0x48];
    s16 x;
    u8 unknown4A[2];
    s16 z;
    u8 unknown4E[0x190 - 0x4E];
    struct ContactCollider body;
    struct ContactCollider attack;
    u8 pad238[0xB26 - 0x238];
    u16 attackPower;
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
    u8 boost;
    s16 timer;
    s16 delay;
    u16 accumulated;
    u16 contacts;
    s16 boostTimer;
    u16 initialAttack;
};

struct ArmorTargetPosition {
    u8 unknown0[0x30];
    s16 x;
    u8 unknown32[2];
    s16 z;
};

// Tentative field meanings: armor pursuit and close-range attack decisions.
void Armor_UpdateFacingDecision(struct ArmorFacingActor *actor)
{
    struct ArmorTargetPosition *player;
    s32 playerX, playerZ, actorX, actorZ;
    s32 deltaX, deltaZ, absX, absZ;

    if (actor->timer > 0) {
        actor->timer--;
    }
    if (actor->boostTimer > 0) {
        actor->boostTimer--;
        if (actor->boostTimer <= 0) {
            actor->decision = 4;
            actor->boost = 0;
            actor->timer = 0x12C;
            actor->attackPower = actor->initialAttack;
            actor->contacts = 0;
            ContactCollider_ClearReactionFlags(&actor->attack, 0x400008);
            ContactCollider_ClearReactionFlags(&actor->body, 0x400008);
        }
    }
    if (actor->delay > 0) {
        actor->delay--;
    }

    if (actor->phase != 0xFF && actor->behavior != ARMOR_BEHAVIOR_APPROACH &&
        actor->behavior != ARMOR_BEHAVIOR_APPROACH_TRAIL &&
        actor->behavior != ARMOR_BEHAVIOR_AXIS_CHASE &&
        actor->behavior != ARMOR_BEHAVIOR_AXIS_CHASE_FAST) {
        return;
    }

    player = (struct ArmorTargetPosition *)gGameState;
    ARMOR_GET_RELATIVE_GRID(deltaX, deltaZ, absX, absZ, playerX = player->x, actorX = actor->x,
                            playerZ = player->z, actorZ = actor->z);

    if (actor->flags & ARMOR_FLAG_ARMORED) {
        switch (actor->decision) {
            case 0:
                if (absX + absZ <= 4) {
                    if (actor->boost)
                        ActorController_SetBehavior(actor, ARMOR_BEHAVIOR_AXIS_CHASE_FAST);
                    else
                        ActorController_SetBehavior(actor, ARMOR_BEHAVIOR_AXIS_CHASE);
                    actor->decision = 1;
                    actor->timer = 0x168;
                } else {
                    if (actor->boost != 0) {
                        ActorController_SetBehavior(actor, ARMOR_BEHAVIOR_APPROACH_TRAIL);
                        return;
                    }
                    if (actor->delay <= 0)
                        goto approach;
                    goto idle;
                }
                return;
            case 1:
                if (actor->behavior == ARMOR_BEHAVIOR_FACE_AND_SWING) {
                    ActorController_SetBehavior(actor, ARMOR_BEHAVIOR_RETREAT);
                    return;
                }

                {
                    s32 dir;
                    struct ArmorTargetPosition *target = (struct ArmorTargetPosition *)gGameState;
                    dir = Math_Atan2(target->x - actor->x, target->z - actor->z);
                    dir = (dir + 0x20) & 0xC0;
                    if (actor->facing == dir) {
                        s32 total = absX + absZ;
                        if (total > 5) {
                            ActorController_SetBehavior(actor, ARMOR_BEHAVIOR_SCRIPTED_ATTACK);
                            actor->decision = 0;
                            return;
                        }
                        if (total <= 1) {
                            ActorController_SetBehavior(actor, ARMOR_BEHAVIOR_FACE_AND_SWING);
                            return;
                        }
                    }
                    if (actor->timer <= 0 && (deltaX == 0 || deltaZ == 0)) {
                        if (actor->boost != 0) {
                            ActorController_SetBehavior(actor, ARMOR_BEHAVIOR_FACE_RUN_AND_SLIDE);
                        } else {
                            ActorController_SetBehavior(actor, ARMOR_BEHAVIOR_FACE_AND_RUN);
                        }
                        actor->timer = 0x168;
                    } else {
                        if (actor->boost != 0) {
                            ActorController_SetBehavior(actor, ARMOR_BEHAVIOR_AXIS_CHASE_FAST);
                            return;
                        }
                        if (actor->delay <= 0)
                            goto close;
                        goto hold;
                    }
                }
                return;
            case 2:
                ActorController_SetBehavior(actor, ARMOR_BEHAVIOR_FACE_AND_SWING);
                actor->decision = 1;
                actor->timer = 0x168;
                return;
            case 3:
                if ((u8)(actor->behavior - 10) > 1 &&
                    actor->behavior != ARMOR_BEHAVIOR_GUARD_SLOW) {
                    ActorController_SetBehavior(actor, ARMOR_BEHAVIOR_GUARD_HOLD);
                    return;
                }
                if (actor->timer <= 0) {
                    ActorController_SetBehavior(actor, ARMOR_BEHAVIOR_GUARD_SILENT);
                    actor->decision = 0;
                    actor->accumulated = 0;
                } else {
                    if (actor->boost != 0) {
                        ActorController_SetBehavior(actor, ARMOR_BEHAVIOR_GUARD_SILENT);
                        actor->decision = 0;
                        actor->accumulated = 0;
                    }
                }
                return;
            case 4:
                if (actor->timer <= 0) {
                    ActorController_SetBehavior(actor, ARMOR_BEHAVIOR_APPROACH);
                    actor->decision = 0;
                    actor->boost = 0;
                    actor->contacts = 0;
                    return;
                } else {
                    ActorController_SetBehavior(actor, ARMOR_BEHAVIOR_STOP);
                    return;
                }
        }
        return;
    }

    if (actor->type == 0xF) {
        ActorController_SetBehavior(actor, ARMOR_BEHAVIOR_FORM_CHANGE);
        return;
    }
    switch (actor->decision) {
        case 0:
            if (absX + absZ <= 4) {
                if (actor->boost)
                    ActorController_SetBehavior(actor, ARMOR_BEHAVIOR_AXIS_CHASE_FAST);
                else
                    ActorController_SetBehavior(actor, ARMOR_BEHAVIOR_AXIS_CHASE);
                actor->decision = 1;
                actor->timer = 0x168;
            } else {
                if (actor->boost == 0 && actor->delay > 0)
                    goto idle;
            approach:
                ActorController_SetBehavior(actor, ARMOR_BEHAVIOR_APPROACH_TRAIL);
                return;
            idle:
                ActorController_SetBehavior(actor, ARMOR_BEHAVIOR_APPROACH);
            }
            return;
        case 1:
            if (actor->behavior == ARMOR_BEHAVIOR_FACE_AND_SWING) {
                ActorController_SetBehavior(actor, ARMOR_BEHAVIOR_RETREAT);
                return;
            }

            {
                s32 dir;
                dir = Math_Atan2(playerX - actorX, playerZ - actorZ);
                dir = (dir + 0x20) & 0xC0;
                if (actor->facing == dir) {
                    s32 total = absX + absZ;
                    if (total > 5) {
                        ActorController_SetBehavior(actor, ARMOR_BEHAVIOR_SCRIPTED_ATTACK);
                        actor->decision = 0;
                        return;
                    }
                    if (total <= 1) {
                        ActorController_SetBehavior(actor, ARMOR_BEHAVIOR_FACE_AND_SWING);
                        return;
                    }
                }
                if (actor->timer <= 0 && (deltaX == 0 || deltaZ == 0)) {
                    if (actor->boost != 0) {
                        ActorController_SetBehavior(actor, ARMOR_BEHAVIOR_FACE_RUN_AND_SLIDE);
                    } else {
                        ActorController_SetBehavior(actor, ARMOR_BEHAVIOR_FACE_AND_RUN);
                    }
                    actor->timer = 0x168;
                } else {
                    if (actor->boost == 0 && actor->delay > 0)
                        goto hold;
                close:
                    ActorController_SetBehavior(actor, ARMOR_BEHAVIOR_AXIS_CHASE_FAST);
                    return;
                hold:
                    ActorController_SetBehavior(actor, ARMOR_BEHAVIOR_AXIS_CHASE);
                }
            }
            return;
        case 2:
            ActorController_SetBehavior(actor, ARMOR_BEHAVIOR_FACE_AND_SWING);
            actor->decision = 1;
            actor->timer = 0x168;
            return;
        case 4:
            if (actor->timer <= 0) {
                ActorController_SetBehavior(actor, ARMOR_BEHAVIOR_APPROACH);
                actor->decision = 0;
                actor->boost = 0;
                actor->contacts = 0;
                return;
            } else {
                ActorController_SetBehavior(actor, ARMOR_BEHAVIOR_STOP);
                return;
            }
    }
}
