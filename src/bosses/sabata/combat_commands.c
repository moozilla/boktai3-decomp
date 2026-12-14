#include "bosses/sabata/sabata_state_commands.h"
#include "scene/motion/scene_facing.h"

void Sabata_BeginCombatPhase(struct Sabata *volume, s32 phase)
{
    volume->requestedVariant = volume->base.actionPhase;
    volume->requestPhase = phase;
}

static inline void update_facing(struct Sabata *actor, u8 *facingDirection)
{
    actor->base.animationFacing4 = SceneFacing_FourWay(*facingDirection);
    actor->base.animationFacing8 = SceneFacing_EightWay(*facingDirection);
}

s32 ActorEffect_StepTurn(struct Sabata *actor, s32 frame, s32 start, s32 period, s32 mode)
{
    s32 elapsed = frame - start;
    s32 step = elapsed / period;
    s32 remainder;
    u8 *direction;
    if (elapsed < 0)
        return 0;
    remainder = sub_08249350(elapsed, period);
    switch (mode) {
        case 0:
            if (remainder)
                return 0;
            if (step == 4)
                return 1;
            if (step > 4)
                return 0;
            if (step == 0 || step == 3) {
                direction = &actor->base.body.direction;
                *direction += 32;
            } else {
                direction = &actor->base.body.direction;
                *direction -= 32;
            }
            update_facing(actor, direction);
            break;
        case 1: {
            s32 quarter = period >> 2;
            if (remainder && remainder != quarter)
                return 0;
            if (step == 4 && remainder == 0)
                return 1;
            if (step > 4)
                return 0;
            if (step == 0 || step == 3) {
                direction = &actor->base.body.direction;
                *direction += 32;
            } else {
                direction = &actor->base.body.direction;
                *direction -= 32;
            }
            update_facing(actor, direction);
            break;
        }
    }
    Sabata_SetState(actor, 1);
    return 0;
}

s32 SabataState_BeginDepletedState(struct Sabata *actor)
{
    s32 result;
    u32 mask;
    actor->base.vulnerable = 1;
    if (actor->base.health <= 0) {
        u32 mask = 2;
        actor->base.actionFlags |= mask;
        Sabata_SetState(actor, 13);
    }
    actor->base.vulnerable = 0;
    mask = 2;
    if (!(actor->base.actionFlags & mask))
        result = 0;
    else {
        Sabata_TriggerVariant(actor, 1, 0, 3);
        result = 1;
    }
    return result;
}

void SabataState_UpdateDepletedState(struct SabataActorStateOwner *owner)
{
    struct Sabata *actor = &owner->actor;
    if (SabataState_TakeEntryTrigger(&owner->actor)) {
        Sabata_SetState(&owner->actor, 1);
    }
    if (ActorMovement_CanReachTarget(actor))
        Sabata_BeginCombatPhase(&owner->actor, 1);
    else if (Sabata_GetAttackActivity(&owner->actor))
        Sabata_BeginCombatPhase(&owner->actor, 2);
    else if (owner->actor.base.actionTimer > 60) {
        Sabata_RequestRestart(&owner->actor);
    }
    owner->actor.base.actionTimer++;
}

static inline s32 RandomValue(void)
{
    u32 offset;
    gRandomIndex = (gRandomIndex + 1) & 0x3ff;
    offset = gRandomIndex * 2;
    return *(u16 *)(offset + (u32)gRandomTable);
}

void SabataState_UpdateRandomAnimation(struct SabataActorStateOwner *owner)
{
    struct Sabata *actor = &owner->actor;
    s32 duration;
    s32 result;
    u32 state;
    if (SabataState_TakeEntryTrigger(actor)) {
        actor->pathId = (RandomValue() >> 8) & 3;
        if (Path_PickRandomPoint(&actor->movementTarget, actor->pathId) >= 0)
            actor->movementMode = 3;
        state = 4;
        owner->actor.base.actionAnimation = state;
    }
    duration = actor->mode == 1 ? 20 : 60;
    if (ActorMovement_CanReachTarget(actor))
        Sabata_BeginCombatPhase(&owner->actor, 1);
    else if (Sabata_GetAttackActivity(&owner->actor))
        Sabata_BeginCombatPhase(&owner->actor, 2);
    else if (Sabata_FindNearbyAttackPosition(actor) == 1)
        Sabata_BeginCombatPhase(&owner->actor, 3);
    if (actor->requestMode == 2)
        result = ActorEffect_StepTurn(&owner->actor, owner->actor.base.actionTimer, duration, duration, 1);
    else
        result = ActorEffect_StepTurn(&owner->actor, owner->actor.base.actionTimer, duration, duration, 0);
    if (result) {
        Sabata_RequestRestart(&owner->actor);
    }
    owner->actor.base.actionTimer++;
}

void SabataState_UpdateSelectedAnimation(struct SabataActorStateOwner *owner)
{
    struct Sabata *actor = &owner->actor;
    s32 result;
    u32 state;
    if (SabataState_TakeEntryTrigger(&owner->actor)) {
        if (!SabataPosition_TestPath(actor, &actor->savedPosition)) {
            Sabata_RequestRestart(&owner->actor);
            owner->actor.base.actionAnimation = 1;
            return;
        }
        actor->movementMode = 3;
        actor->movementTarget = actor->savedPosition;
        state = 4;
        owner->actor.base.actionAnimation = state;
    }
    if (ActorMovement_CanReachTarget(actor))
        Sabata_BeginCombatPhase(&owner->actor, 1);
    else if (Sabata_GetAttackActivity(&owner->actor))
        Sabata_BeginCombatPhase(&owner->actor, 2);
    else if (owner->actor.base.actionTimer > 60 && Sabata_FindNearbyAttackPosition(actor) == 1)
        Sabata_BeginCombatPhase(&owner->actor, 3);
    if (actor->requestMode == 2)
        result = ActorEffect_StepTurn(&owner->actor, owner->actor.base.actionTimer, 30, 10, 1);
    else
        result = ActorEffect_StepTurn(&owner->actor, owner->actor.base.actionTimer, 30, 10, 0);
    if (result) {
        Sabata_RequestRestart(&owner->actor);
    }
    owner->actor.base.actionTimer++;
}

void SabataState_BeginReverseAnimation(struct SabataActorStateOwner *owner)
{
    struct Sabata *actor = &owner->actor;
    u32 state;
    if (SabataState_TakeEntryTrigger(&owner->actor)) {
        actor->movementMode = 3;
        SabataImpact_FindNearbyPoint(actor, &actor->movementTarget, (actor->direction + 128) & 255);
        state = 4;
        owner->actor.base.actionAnimation = state;
    }
    if (Sabata_TakeReachedTarget(actor)) {
        Sabata_RequestRestart(&owner->actor);
        owner->actor.base.actionAnimation = 1;
    } else if (owner->actor.base.actionFinished) {
        Sabata_RequestRestart(&owner->actor);
        owner->actor.base.actionAnimation = 1;
    }
}

void SabataState_UpdateRestartableAnimation(struct SabataActorStateOwner *owner)
{
    struct Sabata *actor = &owner->actor;
    u32 nextState;
    u32 state;
    u8 *request;
    if (SabataState_TakeEntryTrigger(&owner->actor)) {
        actor->movementMode = 3;
        ActorVariation_SelectRandomPair(actor, &actor->movementTarget);
        actor->targetReached = 0;
        state = 4;
        owner->actor.base.actionAnimation = state;
    }
    if (Sabata_GetAttackActivity(&owner->actor))
        Sabata_BeginCombatPhase(&owner->actor, 2);
    else if (Sabata_TakeReachedTarget(actor)) {
        owner->actor.requestedVariant = owner->actor.base.actionPhase;
        request = &owner->actor.request;
        nextState = 1;
        *request = 1;
        owner->actor.requestPhase = 0;
        goto setState;
    } else if (owner->actor.base.actionFinished) {
        actor->movementMode = 3;
        nextState = 4;
    setState:
        owner->actor.base.actionAnimation = nextState;
    }
}
