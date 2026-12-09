#include "bosses/sabata/sabata_combat_states.h"

static inline s32 GetPulseTrigger(struct SabataActorStateOwner *owner, u8 **trigger)
{
    *trigger = &owner->actor.triggered;
    return **trigger;
}

static inline s32 RandomValue(void)
{
    u16 *values = gRandomTable;
    u32 offset;
    gRandomIndex = (gRandomIndex + 1) & 1023;
    offset = gRandomIndex * 2;
    return *(u16 *)(offset + (u32)values);
}

void Sabata_UpdateTimedAttackChoice(struct SabataActorState *actor)
{
    struct SabataActorState *stateData = actor;
    if (SabataState_TakeEntryTrigger(actor)) {
        stateData->animationState = 3;
        stateData->movementTarget = stateData->nearbyPosition;
        Sabata_SetState(actor, 5);
        stateData->animationPhase = 0;
    }
    if (actor->timer == 30) {
        stateData->animationState = 3;
        Sabata_SetState(actor, 4);
    } else if (ActorMovement_CanReachTarget(stateData))
        Sabata_BeginCombatPhase(actor, 1);
    else if (Sabata_GetAttackActivity(actor))
        Sabata_BeginCombatPhase(actor, 2);
    else if (actor->timer > 60 && Sabata_FindNearbyAttackPosition(stateData) == 1)
        Sabata_BeginCombatPhase(actor, 3);
    else if (actor->timer > 600 || Sabata_TakeReachedTarget(stateData)) {
        Sabata_RequestRestart(actor);
    } else if (actor->pending) {
        stateData->animationState = 3;
        Sabata_SetState(actor, 4);
    }
    actor->timer++;
}

void Sabata_WaitBeforeRestart(struct SabataActorState *actor)
{
    struct SabataActorState *stateData = actor;
    if (SabataState_TakeEntryTrigger(actor)) {
        Sabata_SetState(actor, 5);
    }
    stateData->decisionTimeout = 600;
    if (actor->timer > 30) {
        Sabata_RequestRestart(actor);
    }
    actor->timer++;
}

void Sabata_UpdateTurningAttackChoice(struct SabataActorStateOwner *input)
{
    struct SabataActorStateOwner *actor;
    u8 *trigger;
    s32 result;
    actor = input;
    if (GetPulseTrigger(input, &trigger)) {
        actor = (struct SabataActorStateOwner *)(trigger - (&input->actor.triggered - (u8 *)input));
        actor->actor.triggered = 0;
        input->actor.pending = 0;
    }
    if (ActorMovement_CanReachTarget(&actor->actor))
        Sabata_BeginCombatPhase(&input->actor, 1);
    else if (Sabata_GetAttackActivity(&input->actor))
        Sabata_BeginCombatPhase(&input->actor, 2);
    else if (input->actor.timer > 60 && Sabata_FindNearbyAttackPosition(&actor->actor) == 1)
        Sabata_BeginCombatPhase(&input->actor, 3);
    else if (input->actor.timer > 210) {
        Sabata_RequestRestart(&input->actor);
    }
    if (actor->actor.requestMode == 2)
        result = ActorEffect_StepTurn(&input->actor, input->actor.timer, 30, 30, 1);
    else
        result = ActorEffect_StepTurn(&input->actor, input->actor.timer, 30, 30, 0);
    if (result) {
        Sabata_SetState(&input->actor, 6);
    }
    input->actor.timer++;
}

void Sabata_FollowHazardPath(struct SabataActorState *actor)
{
    struct SabataActorState *path = actor;
    if (SabataState_TakeEntryTrigger(actor)) {
        path->animationState = 3;
        path->animationIndex = (RandomValue() >> 8) & 3;
        path->animationDetail = Mod(RandomValue(), 5);
        Path_GetPointPositionById(&path->movementTarget, path->animationIndex,
                                  path->animationDetail);
        Sabata_SetState(actor, 4);
        path->attackFlags |= 2;
    }
    if (Sabata_GetAttackActivity(actor))
        Sabata_BeginCombatPhase(actor, 2);
    if (actor->pending == 1) {
        if (Sabata_TakeReachedTarget(path)) {
            path->animationDetail++;
            if (++actor->timer > 3) {
                Sabata_RequestRestart(actor);
            } else
                AnimatedHazard_CreateProximity(&actor->body.position, path->hazardParameter, 800,
                                               60);
            Path_GetPointPositionById(&path->movementTarget, path->animationIndex,
                                      path->animationDetail);
            path->animationState = 3;
            Sabata_SetState(actor, 4);
        } else {
            path->animationState = 3;
            Sabata_SetState(actor, 4);
        }
    }
}

void Sabata_WaitForAttackActivity(struct SabataActorState *actor)
{
    struct SabataActorState *stateData = actor;
    if (SabataState_TakeEntryTrigger(actor)) {
        Sabata_SetState(actor, 8);
    }
    if (Sabata_GetAttackActivity(actor)) {
        Sabata_BeginCombatPhase(actor, 2);
        stateData->attackFlags |= 1;
    } else if (actor->timer > 600) {
        Sabata_RequestRestart(actor);
    }
    actor->timer++;
}

void SceneActorState_UpdateAnimationRequest(struct SabataActorState *actor)
{
    if (SabataState_TakeEntryTrigger(actor)) {
        Sabata_SetState(actor, 7);
    }
    if (actor->pending == 1) {
        actor->state = 1;
        Sabata_RequestRestart(actor);
    }
    actor->timer++;
}

void Sabata_WaitForPendingAttackEvent(struct SabataActorState *actor)
{
    struct SabataActorState *stateData = actor;
    if (SabataState_TakeEntryTrigger(actor)) {
        Sabata_SetState(actor, 2);
    } else if (actor->pending == 1) {
        if (stateData->transitionBlocked)
            Sabata_BeginCombatPhase(actor, 1);
        else {
            Sabata_RequestRestart(actor);
        }
    }
    actor->timer++;
}

void Sabata_UpdateAttackThreshold(struct SabataActorState *actor)
{
    struct SabataActorState *stateData = actor;
    if (SabataState_TakeEntryTrigger(actor)) {
        stateData->animationState = 3;
        ActorMovement_FindQuarterTurnPoint(stateData, &stateData->movementTarget);
        Sabata_SetState(actor, 4);
    } else if (actor->timer < 60 && actor->threshold > 0x10000) {
        if (actor->pending == 1) {
            stateData->animationState = 3;
            ActorMovement_FindQuarterTurnPoint(stateData, &stateData->movementTarget);
            Sabata_SetState(actor, 4);
        }
    } else if (actor->controlPhase == 3) {
        if (actor->pending == 1) {
            Sabata_RequestRestart(actor);
        }
    } else if (actor->pending == 1) {
        if (stateData->requestMode == 0)
            stateData->animationState = 0;
        else
            stateData->animationState = 1;
        Sabata_SetState(actor, 3);
    }
    if (Sabata_GetAttackActivity(actor) == 2)
        Sabata_BeginCombatPhase(actor, 2);
    actor->timer++;
}

void Sabata_ClearCombatEntryTrigger(struct SabataActorState *actor)
{
    SabataState_TakeEntryTrigger(actor);
}

void Sabata_WaitForVariantTrigger(struct SabataActorState *actor)
{
    u32 mask;
    u32 flags;
    if (SabataState_TakeEntryTrigger(actor)) {
        Sabata_SetState(actor, 0xc);
    }
    mask = 1;
    flags = actor->flags & mask;
    if (flags == 0) {
        Sabata_TriggerVariant(actor, 0, 0, 0xe);
        Sabata_SetState(actor, 1);
    } else
        actor->timer++;
}

void SabataState_UpdateTrigger(struct SabataActorState *actor)
{
    struct SabataActorState *actorData = actor;
    if (SabataState_TakeEntryTrigger(actor)) {
        Sabata_SetState(actor, 9);
        ActorExtension_ResetState(actorData);
        actorData->hitParameter = 0x70;
    }
    if (actor->pending) {
        Sabata_RequestRestart(actor);
    }
    actor->timer++;
}

void SabataState_UpdateConditionalTrigger(struct SabataActorState *actor)
{
    if (SabataState_TakeEntryTrigger(actor)) {
        Sabata_SetState(actor, 10);
    }
    if (Sabata_GetAttackActivity(actor)) {
        Sabata_BeginCombatPhase(actor, 2);
    } else if (actor->pending) {
        Sabata_RequestRestart(actor);
    }
    actor->timer++;
}
