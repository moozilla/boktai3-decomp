#include "bosses/sabata/sabata_combat_states.h"

static inline s32 GetPulseTrigger(struct SabataActorStateOwner *owner, u8 **trigger)
{
    *trigger = &owner->actor.base.actionEnter;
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

void Sabata_UpdateTimedAttackChoice(struct Sabata *actor)
{
    struct Sabata *stateData = actor;
    if (SabataState_TakeEntryTrigger(actor)) {
        stateData->movementMode = 3;
        stateData->movementTarget = stateData->nearbyPosition;
        Sabata_SetState(actor, 5);
        stateData->targetReached = 0;
    }
    if (actor->base.actionTimer == 30) {
        stateData->movementMode = 3;
        Sabata_SetState(actor, 4);
    } else if (ActorMovement_CanReachTarget(stateData))
        Sabata_BeginCombatPhase(actor, 1);
    else if (Sabata_GetAttackActivity(actor))
        Sabata_BeginCombatPhase(actor, 2);
    else if (actor->base.actionTimer > 60 && Sabata_FindNearbyAttackPosition(stateData) == 1)
        Sabata_BeginCombatPhase(actor, 3);
    else if (actor->base.actionTimer > 600 || Sabata_TakeReachedTarget(stateData)) {
        Sabata_RequestRestart(actor);
    } else if (actor->base.actionFinished) {
        stateData->movementMode = 3;
        Sabata_SetState(actor, 4);
    }
    actor->base.actionTimer++;
}

void Sabata_WaitBeforeRestart(struct Sabata *actor)
{
    struct Sabata *stateData = actor;
    if (SabataState_TakeEntryTrigger(actor)) {
        Sabata_SetState(actor, 5);
    }
    stateData->decisionTimeout = 600;
    if (actor->base.actionTimer > 30) {
        Sabata_RequestRestart(actor);
    }
    actor->base.actionTimer++;
}

void Sabata_UpdateTurningAttackChoice(struct SabataActorStateOwner *input)
{
    struct SabataActorStateOwner *actor;
    u8 *trigger;
    s32 result;
    actor = input;
    if (GetPulseTrigger(input, &trigger)) {
        actor = (struct SabataActorStateOwner *)(trigger - (&input->actor.base.actionEnter - (u8 *)input));
        actor->actor.base.actionEnter = 0;
        input->actor.base.actionFinished = 0;
    }
    if (ActorMovement_CanReachTarget(&actor->actor))
        Sabata_BeginCombatPhase(&input->actor, 1);
    else if (Sabata_GetAttackActivity(&input->actor))
        Sabata_BeginCombatPhase(&input->actor, 2);
    else if (input->actor.base.actionTimer > 60 && Sabata_FindNearbyAttackPosition(&actor->actor) == 1)
        Sabata_BeginCombatPhase(&input->actor, 3);
    else if (input->actor.base.actionTimer > 210) {
        Sabata_RequestRestart(&input->actor);
    }
    if (actor->actor.requestMode == 2)
        result = ActorEffect_StepTurn(&input->actor, input->actor.base.actionTimer, 30, 30, 1);
    else
        result = ActorEffect_StepTurn(&input->actor, input->actor.base.actionTimer, 30, 30, 0);
    if (result) {
        Sabata_SetState(&input->actor, 6);
    }
    input->actor.base.actionTimer++;
}

void Sabata_FollowHazardPath(struct Sabata *actor)
{
    struct Sabata *path = actor;
    if (SabataState_TakeEntryTrigger(actor)) {
        path->movementMode = 3;
        path->pathId = (RandomValue() >> 8) & 3;
        path->pointId = Mod(RandomValue(), 5);
        Path_GetPointPositionById(&path->movementTarget, path->pathId,
                                  path->pointId);
        Sabata_SetState(actor, 4);
        path->attackFlags |= 2;
    }
    if (Sabata_GetAttackActivity(actor))
        Sabata_BeginCombatPhase(actor, 2);
    if (actor->base.actionFinished == 1) {
        if (Sabata_TakeReachedTarget(path)) {
            path->pointId++;
            if (++actor->base.actionTimer > 3) {
                Sabata_RequestRestart(actor);
            } else
                AnimatedHazard_CreateProximity(&actor->base.body.position, path->hazardParameter, 800,
                                               60);
            Path_GetPointPositionById(&path->movementTarget, path->pathId,
                                      path->pointId);
            path->movementMode = 3;
            Sabata_SetState(actor, 4);
        } else {
            path->movementMode = 3;
            Sabata_SetState(actor, 4);
        }
    }
}

void Sabata_WaitForAttackActivity(struct Sabata *actor)
{
    struct Sabata *stateData = actor;
    if (SabataState_TakeEntryTrigger(actor)) {
        Sabata_SetState(actor, 8);
    }
    if (Sabata_GetAttackActivity(actor)) {
        Sabata_BeginCombatPhase(actor, 2);
        stateData->attackFlags |= 1;
    } else if (actor->base.actionTimer > 600) {
        Sabata_RequestRestart(actor);
    }
    actor->base.actionTimer++;
}

void SceneActorState_UpdateAnimationRequest(struct Sabata *actor)
{
    if (SabataState_TakeEntryTrigger(actor)) {
        Sabata_SetState(actor, 7);
    }
    if (actor->base.actionFinished == 1) {
        actor->base.actionAnimation = 1;
        Sabata_RequestRestart(actor);
    }
    actor->base.actionTimer++;
}

void Sabata_WaitForPendingAttackEvent(struct Sabata *actor)
{
    struct Sabata *stateData = actor;
    if (SabataState_TakeEntryTrigger(actor)) {
        Sabata_SetState(actor, 2);
    } else if (actor->base.actionFinished == 1) {
        if (stateData->transitionBlocked)
            Sabata_BeginCombatPhase(actor, 1);
        else {
            Sabata_RequestRestart(actor);
        }
    }
    actor->base.actionTimer++;
}

void Sabata_UpdateAttackThreshold(struct Sabata *actor)
{
    struct Sabata *stateData = actor;
    if (SabataState_TakeEntryTrigger(actor)) {
        stateData->movementMode = 3;
        ActorMovement_FindQuarterTurnPoint(stateData, &stateData->movementTarget);
        Sabata_SetState(actor, 4);
    } else if (actor->base.actionTimer < 60 && actor->base.playerDistances[0] > 0x10000) {
        if (actor->base.actionFinished == 1) {
            stateData->movementMode = 3;
            ActorMovement_FindQuarterTurnPoint(stateData, &stateData->movementTarget);
            Sabata_SetState(actor, 4);
        }
    } else if (actor->base.actionState == 3) {
        if (actor->base.actionFinished == 1) {
            Sabata_RequestRestart(actor);
        }
    } else if (actor->base.actionFinished == 1) {
        if (stateData->requestMode == 0)
            stateData->movementMode = 0;
        else
            stateData->movementMode = 1;
        Sabata_SetState(actor, 3);
    }
    if (Sabata_GetAttackActivity(actor) == 2)
        Sabata_BeginCombatPhase(actor, 2);
    actor->base.actionTimer++;
}

void Sabata_ClearCombatEntryTrigger(struct Sabata *actor)
{
    SabataState_TakeEntryTrigger(actor);
}

void Sabata_WaitForVariantTrigger(struct Sabata *actor)
{
    u32 mask;
    u32 flags;
    if (SabataState_TakeEntryTrigger(actor)) {
        Sabata_SetState(actor, 0xc);
    }
    mask = 1;
    flags = actor->base.actionFlags & mask;
    if (flags == 0) {
        Sabata_TriggerVariant(actor, 0, 0, 0xe);
        Sabata_SetState(actor, 1);
    } else
        actor->base.actionTimer++;
}

void SabataState_UpdateTrigger(struct Sabata *actor)
{
    struct Sabata *actorData = actor;
    if (SabataState_TakeEntryTrigger(actor)) {
        Sabata_SetState(actor, 9);
        ActorExtension_ResetState(actorData);
        actorData->hitParameter = 0x70;
    }
    if (actor->base.actionFinished) {
        Sabata_RequestRestart(actor);
    }
    actor->base.actionTimer++;
}

void SabataState_UpdateConditionalTrigger(struct Sabata *actor)
{
    if (SabataState_TakeEntryTrigger(actor)) {
        Sabata_SetState(actor, 10);
    }
    if (Sabata_GetAttackActivity(actor)) {
        Sabata_BeginCombatPhase(actor, 2);
    } else if (actor->base.actionFinished) {
        Sabata_RequestRestart(actor);
    }
    actor->base.actionTimer++;
}
