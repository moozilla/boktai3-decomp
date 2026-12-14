#include "global.h"
#include "scene/collision/contact_collider.h"
#include "system/game_state/game_state.h"
#include "monsters/armor/scene_combat_colliders.h"

void ActorController_SetBehavior(void *, s32);
void ActorController_SetBehaviorIfFinished(void *, s32);
s32 Armor_IsSequenceIncomplete(void *);
s32 Math_Atan2(s32, s32);

/* Prepare a charge and clear the body and attack-part flags. */
static inline void Armor_BeginCharge(struct SceneCombatActor *p)
{
    u16 damage;
    p->state.common.step = 5;
    p->state.common.attackCooldown = 0x12C;
    p->attack = p->state.common.savedAttack;
    damage = p->state.common.savedDefense;
    p->defense = damage;
    p->colliderGroup.colliders[2].unknown3C = damage;
    ContactCollider_ClearReactionFlags(&p->colliderGroup.colliders[1], 0x200004);
    ContactCollider_ClearReactionFlags(&p->colliderGroup.colliders[0], 0x200004);
}

/* Select an aligned strike, then handle the timed fallback. */
static inline void Armor_AimAtPlayer(struct SceneCombatActor *p, s32 ax, s32 az, s32 timed)
{
    struct GameState *tgt;
    s32 dx, dz, dir;

    tgt = gGameState;
    dx = tgt->positionX - p->body.position.x;
    dz = tgt->positionZ - p->body.position.z;
    dir = Math_Atan2(dx, dz);
    dir = (dir + 0x20) & 0xC0;
    if (p->heading == dir && ax + az <= 2) {
        ActorController_SetBehavior(p, ARMOR_BEHAVIOR_FACE_AND_SWING);
        return;
    }
    if (timed) {
        if (p->state.full.cycleTimer > 0x12C && Armor_IsSequenceIncomplete(&p->parts)) {
            ActorController_SetBehavior(p, ARMOR_BEHAVIOR_DROP_PARTS);
            p->state.full.cycleTimer = 0;
            return;
        }
    }
    if (p->state.common.secondaryCooldown <= 0)
        ActorController_SetBehaviorIfFinished(p, ARMOR_BEHAVIOR_CIRCLE_SCATTER);
    else
        ActorController_SetBehaviorIfFinished(p, ARMOR_BEHAVIOR_CIRCLE);
}

// confidence=low: manages aligned strikes, recovery and charge preparation.
void Armor_UpdateAlignedChargeWithRecovery(struct SceneCombatActor *p)
{
    s32 dx, dz, ax, az;
    if (p->state.common.attackCooldown > 0)
        p->state.common.attackCooldown--;
    if (p->state.common.secondaryCooldown > 0)
        p->state.common.secondaryCooldown--;
    if (p->state.common.sequenceTimer > 0)
        p->state.common.sequenceTimer--;
    if (p->behaviorPhase != 0xFF && p->behavior != ARMOR_BEHAVIOR_APPROACH &&
        p->behavior != ARMOR_BEHAVIOR_APPROACH_SCATTER && p->behavior != ARMOR_BEHAVIOR_CIRCLE &&
        p->behavior != ARMOR_BEHAVIOR_CIRCLE_SCATTER)
        return;
    dx = gGameState->positionX - p->body.position.x;
    dz = gGameState->positionZ - p->body.position.z;
    dx = (dx + 128) >> 8;
    dz = (dz + 128) >> 8;
    ax = dx;
    az = dz;
    if (dx < 0)
        ax = -dx;
    if (dz < 0)
        az = -dz;

    if (p->flags & ARMOR_FLAG_ARMORED) {
        switch (p->state.common.step) {
            case 0:
                if (p->flags & ARMOR_FLAG_GUARDING) {
                    ActorController_SetBehavior(p, ARMOR_BEHAVIOR_GUARD_SILENT);
                    return;
                }
                if (dx == 0) {
                    if (p->behavior != ARMOR_BEHAVIOR_APPROACH) {
                        ActorController_SetBehaviorIfFinished(p, ARMOR_BEHAVIOR_APPROACH);
                        return;
                    }
                    if (!(p->navigation.status & NAV_ROUTE_DIRECT)) {
                        ActorController_SetBehaviorIfFinished(p, ARMOR_BEHAVIOR_APPROACH);
                        return;
                    }
                    {
                        ActorController_SetBehavior(p, ARMOR_BEHAVIOR_FACE_AND_RUN);
                        return;
                    }
                } else if (dz == 0) {
                    if (p->behavior == ARMOR_BEHAVIOR_APPROACH) {
                        if (p->navigation.status & NAV_ROUTE_DIRECT) {
                            ActorController_SetBehavior(p, ARMOR_BEHAVIOR_FACE_AND_RUN);
                            return;
                        }
                    }
                    {
                        ActorController_SetBehaviorIfFinished(p, ARMOR_BEHAVIOR_APPROACH);
                        return;
                    }
                } else
                    ActorController_SetBehaviorIfFinished(p, ARMOR_BEHAVIOR_APPROACH);
                return;
            case 1:
                if (p->state.common.attackCooldown <= 0) {
                    ActorController_SetBehavior(p, ARMOR_BEHAVIOR_APPROACH);
                    p->state.common.step = 0;
                    p->state.common.modeTimer = 0;
                    p->state.common.stepTimer = 0;
                    return;
                } else {
                    if (p->behavior == ARMOR_BEHAVIOR_FACE_AND_SWING) {
                        ActorController_SetBehavior(p, ARMOR_BEHAVIOR_GUARD);
                        p->state.common.sequenceTimer = 120;
                        return;
                    }
                    if (p->behavior == ARMOR_BEHAVIOR_RESET) {
                        ActorController_SetBehavior(p, ARMOR_BEHAVIOR_GUARD);
                        p->state.common.sequenceTimer = 0x78;
                        return;
                    }
                    if ((u8)(p->behavior - 10) <= 1 || p->behavior == ARMOR_BEHAVIOR_GUARD_SLOW) {
                        if (p->state.common.sequenceTimer > 0)
                            return;
                    }
                    Armor_AimAtPlayer(p, ax, az, 0);
                    return;
                }
            case 2:
                if (p->state.common.attackCooldown <= 0) {
                    ActorController_SetBehavior(p, ARMOR_BEHAVIOR_FACE_DOWN);
                    p->state.common.step = 0;
                } else
                    ActorController_SetBehaviorIfFinished(p, ARMOR_BEHAVIOR_SPIN);
                return;
            case 3:
                if (p->state.common.secondaryCooldown <= 0)
                    Armor_BeginCharge(p);
                else {
                    if (p->flags & ARMOR_FLAG_GUARDING) {
                        ActorController_SetBehavior(p, ARMOR_BEHAVIOR_GUARD_SILENT);
                        return;
                    }
                    if (dx == 0) {
                        if (p->behavior != ARMOR_BEHAVIOR_APPROACH_SCATTER) {
                            ActorController_SetBehaviorIfFinished(p,
                                                                  ARMOR_BEHAVIOR_APPROACH_SCATTER);
                            return;
                        }
                        if (!(p->navigation.status & NAV_ROUTE_DIRECT)) {
                            ActorController_SetBehaviorIfFinished(p,
                                                                  ARMOR_BEHAVIOR_APPROACH_SCATTER);
                            return;
                        }
                        {
                            ActorController_SetBehavior(p, ARMOR_BEHAVIOR_FACE_AND_RUN_SCATTER);
                            return;
                        }
                    } else if (dz == 0) {
                        if (p->behavior == ARMOR_BEHAVIOR_APPROACH_SCATTER) {
                            if (p->navigation.status & NAV_ROUTE_DIRECT) {
                                ActorController_SetBehavior(p, ARMOR_BEHAVIOR_FACE_AND_RUN_SCATTER);
                                return;
                            }
                        }
                        {
                            ActorController_SetBehaviorIfFinished(p,
                                                                  ARMOR_BEHAVIOR_APPROACH_SCATTER);
                            return;
                        }
                    } else
                        ActorController_SetBehaviorIfFinished(p, ARMOR_BEHAVIOR_APPROACH_SCATTER);
                }
                return;
            case 4:
                if (p->state.common.attackCooldown <= 0) {
                    ActorController_SetBehavior(p, ARMOR_BEHAVIOR_FACE_DOWN);
                    p->state.common.step = 3;
                } else
                    ActorController_SetBehaviorIfFinished(p, ARMOR_BEHAVIOR_SPIN);
                return;
            case 5:
                if (p->state.common.attackCooldown <= 0)
                    p->state.common.step = 0;
                else
                    ActorController_SetBehaviorIfFinished(p, ARMOR_BEHAVIOR_STOP);
                return;
        }
    } else {
        if (p->kind == ARMOR_KIND_DUAL) {
            ActorController_SetBehavior(p, ARMOR_BEHAVIOR_FORM_CHANGE);
            return;
        }
        switch (p->state.common.step) {
            case 0:
                if (p->flags & ARMOR_FLAG_GUARDING) {
                    ActorController_SetBehavior(p, ARMOR_BEHAVIOR_GUARD_SILENT);
                    return;
                }
                if (dx == 0) {
                    if (p->behavior != ARMOR_BEHAVIOR_APPROACH) {
                        ActorController_SetBehaviorIfFinished(p, ARMOR_BEHAVIOR_APPROACH);
                        return;
                    }
                    if (!(p->navigation.status & NAV_ROUTE_DIRECT)) {
                        ActorController_SetBehaviorIfFinished(p, ARMOR_BEHAVIOR_APPROACH);
                        return;
                    }
                    {
                        ActorController_SetBehavior(p, ARMOR_BEHAVIOR_FACE_AND_RUN);
                        return;
                    }
                } else if (dz == 0) {
                    if (p->behavior != ARMOR_BEHAVIOR_APPROACH) {
                        ActorController_SetBehaviorIfFinished(p, ARMOR_BEHAVIOR_APPROACH);
                        return;
                    }
                    if (!(p->navigation.status & NAV_ROUTE_DIRECT))
                        goto waitAttack;
                    ActorController_SetBehavior(p, ARMOR_BEHAVIOR_FACE_AND_RUN);
                    return;
                waitAttack:
                    ActorController_SetBehaviorIfFinished(p, ARMOR_BEHAVIOR_APPROACH);
                    return;
                } else
                    ActorController_SetBehaviorIfFinished(p, ARMOR_BEHAVIOR_APPROACH);
                return;
            case 1:
                if (p->state.common.attackCooldown <= 0) {
                    p->state.common.step = 0;
                    p->state.common.modeTimer = 0;
                    p->state.common.stepTimer = 0;
                    return;
                } else {
                    if (p->behavior == ARMOR_BEHAVIOR_FACE_AND_SWING) {
                        ActorController_SetBehavior(p, ARMOR_BEHAVIOR_RETREAT);
                        return;
                    }
                    Armor_AimAtPlayer(p, ax, az, 1);
                    return;
                }
            case 2:
                if (p->state.common.attackCooldown <= 0) {
                    ActorController_SetBehavior(p, ARMOR_BEHAVIOR_FACE_DOWN);
                    p->state.common.step = 0;
                } else
                    ActorController_SetBehaviorIfFinished(p, ARMOR_BEHAVIOR_SPIN);
                return;
            case 3:
                if (p->state.common.secondaryCooldown <= 0)
                    Armor_BeginCharge(p);
                else {
                    if (dx == 0) {
                        if (p->behavior != ARMOR_BEHAVIOR_APPROACH_SCATTER) {
                            ActorController_SetBehaviorIfFinished(p,
                                                                  ARMOR_BEHAVIOR_APPROACH_SCATTER);
                            return;
                        }
                        if (!(p->navigation.status & NAV_ROUTE_DIRECT)) {
                            ActorController_SetBehaviorIfFinished(p,
                                                                  ARMOR_BEHAVIOR_APPROACH_SCATTER);
                            return;
                        }
                        {
                            ActorController_SetBehavior(p, ARMOR_BEHAVIOR_FACE_AND_RUN_SCATTER);
                            return;
                        }
                    } else if (dz == 0) {
                        if (p->behavior != ARMOR_BEHAVIOR_APPROACH_SCATTER) {
                            ActorController_SetBehaviorIfFinished(p,
                                                                  ARMOR_BEHAVIOR_APPROACH_SCATTER);
                            return;
                        }
                        if (!(p->navigation.status & NAV_ROUTE_DIRECT))
                            goto waitWait;
                        ActorController_SetBehavior(p, ARMOR_BEHAVIOR_FACE_AND_RUN_SCATTER);
                        return;
                    waitWait:
                        ActorController_SetBehaviorIfFinished(p, ARMOR_BEHAVIOR_APPROACH_SCATTER);
                        return;
                    } else
                        ActorController_SetBehaviorIfFinished(p, ARMOR_BEHAVIOR_APPROACH_SCATTER);
                }
                return;
            case 4:
                if (p->state.common.attackCooldown <= 0) {
                    ActorController_SetBehavior(p, ARMOR_BEHAVIOR_FACE_DOWN);
                    p->state.common.step = 3;
                } else
                    ActorController_SetBehaviorIfFinished(p, ARMOR_BEHAVIOR_SPIN);
                return;
            case 5:
                if (p->state.common.attackCooldown <= 0)
                    p->state.common.step = 0;
                else
                    ActorController_SetBehaviorIfFinished(p, ARMOR_BEHAVIOR_STOP);
                return;
        }
    }
}
