#include "bosses/sabata/sabata_combat_states.h"

static inline s32 GetPulseTrigger(struct Sabata *owner, u8 **trigger)
{
    *trigger = &owner->base.actionEnter;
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
    if (Sabata_TakeStepEntry(actor)) {
        stateData->movementMode = 3;
        stateData->movementTarget = stateData->stimulusPosition;
        Sabata_RequestMove(actor, 5);
        stateData->targetReached = 0;
    }
    if (actor->base.actionTimer == 30) {
        stateData->movementMode = 3;
        Sabata_RequestMove(actor, 4);
    } else if (ActorMovement_CanReachTarget(stateData))
        Sabata_EndStep(actor, 1);
    else if (Sabata_GetAttackActivity(actor))
        Sabata_EndStep(actor, 2);
    else if (actor->base.actionTimer > 60 && Sabata_FindNearbyAttackPosition(stateData) == 1)
        Sabata_EndStep(actor, 3);
    else if (actor->base.actionTimer > 600 || Sabata_TakeReachedTarget(stateData)) {
        Sabata_FinishStep(actor);
    } else if (actor->base.actionFinished) {
        stateData->movementMode = 3;
        Sabata_RequestMove(actor, 4);
    }
    actor->base.actionTimer++;
}

void Sabata_WaitBeforeRestart(struct Sabata *actor)
{
    struct Sabata *stateData = actor;
    if (Sabata_TakeStepEntry(actor)) {
        Sabata_RequestMove(actor, 5);
    }
    stateData->quickTurnTimer = 600;
    if (actor->base.actionTimer > 30) {
        Sabata_FinishStep(actor);
    }
    actor->base.actionTimer++;
}

void Sabata_UpdateTurningAttackChoice(struct Sabata *input)
{
    struct Sabata *actor;
    u8 *trigger;
    s32 result;
    actor = input;
    if (GetPulseTrigger(input, &trigger)) {
        actor = (struct Sabata *)(trigger - (&input->base.actionEnter - (u8 *)input));
        actor->base.actionEnter = 0;
        input->base.actionFinished = 0;
    }
    if (ActorMovement_CanReachTarget(actor))
        Sabata_EndStep(input, 1);
    else if (Sabata_GetAttackActivity(input))
        Sabata_EndStep(input, 2);
    else if (input->base.actionTimer > 60 && Sabata_FindNearbyAttackPosition(actor) == 1)
        Sabata_EndStep(input, 3);
    else if (input->base.actionTimer > 210) {
        Sabata_FinishStep(input);
    }
    if (actor->stage == 2)
        result = ActorEffect_StepTurn(input, input->base.actionTimer, 30, 30, 1);
    else
        result = ActorEffect_StepTurn(input, input->base.actionTimer, 30, 30, 0);
    if (result) {
        Sabata_RequestMove(input, 6);
    }
    input->base.actionTimer++;
}

void Sabata_FollowHazardPath(struct Sabata *actor)
{
    struct Sabata *path = actor;
    if (Sabata_TakeStepEntry(actor)) {
        path->movementMode = 3;
        path->pathId = (RandomValue() >> 8) & 3;
        path->pointId = Mod(RandomValue(), 5);
        Path_GetPointPositionById(&path->movementTarget, path->pathId,
                                  path->pointId);
        Sabata_RequestMove(actor, 4);
        path->attackFlags |= 2;
    }
    if (Sabata_GetAttackActivity(actor))
        Sabata_EndStep(actor, 2);
    if (actor->base.actionFinished == 1) {
        if (Sabata_TakeReachedTarget(path)) {
            path->pointId++;
            if (++actor->base.actionTimer > 3) {
                Sabata_FinishStep(actor);
            } else
                AnimatedHazard_CreateProximity(&actor->base.body.position, path->hazardParameter, 800,
                                               60);
            Path_GetPointPositionById(&path->movementTarget, path->pathId,
                                      path->pointId);
            path->movementMode = 3;
            Sabata_RequestMove(actor, 4);
        } else {
            path->movementMode = 3;
            Sabata_RequestMove(actor, 4);
        }
    }
}

void Sabata_WaitForAttackActivity(struct Sabata *actor)
{
    struct Sabata *stateData = actor;
    if (Sabata_TakeStepEntry(actor)) {
        Sabata_RequestMove(actor, 8);
    }
    if (Sabata_GetAttackActivity(actor)) {
        Sabata_EndStep(actor, 2);
        stateData->attackFlags |= 1;
    } else if (actor->base.actionTimer > 600) {
        Sabata_FinishStep(actor);
    }
    actor->base.actionTimer++;
}

void SceneActorState_UpdateAnimationRequest(struct Sabata *actor)
{
    if (Sabata_TakeStepEntry(actor)) {
        Sabata_RequestMove(actor, 7);
    }
    if (actor->base.actionFinished == 1) {
        actor->base.actionAnimation = 1;
        Sabata_FinishStep(actor);
    }
    actor->base.actionTimer++;
}

void Sabata_WaitForPendingAttackEvent(struct Sabata *actor)
{
    struct Sabata *stateData = actor;
    if (Sabata_TakeStepEntry(actor)) {
        Sabata_RequestMove(actor, 2);
    } else if (actor->base.actionFinished == 1) {
        if (stateData->playerSeen)
            Sabata_EndStep(actor, 1);
        else {
            Sabata_FinishStep(actor);
        }
    }
    actor->base.actionTimer++;
}

void Sabata_UpdateAttackThreshold(struct Sabata *actor)
{
    struct Sabata *stateData = actor;
    if (Sabata_TakeStepEntry(actor)) {
        stateData->movementMode = 3;
        ActorMovement_FindQuarterTurnPoint(stateData, &stateData->movementTarget);
        Sabata_RequestMove(actor, 4);
    } else if (actor->base.actionTimer < 60 && actor->base.playerDistances[0] > 0x10000) {
        if (actor->base.actionFinished == 1) {
            stateData->movementMode = 3;
            ActorMovement_FindQuarterTurnPoint(stateData, &stateData->movementTarget);
            Sabata_RequestMove(actor, 4);
        }
    } else if (actor->base.actionState == 3) {
        if (actor->base.actionFinished == 1) {
            Sabata_FinishStep(actor);
        }
    } else if (actor->base.actionFinished == 1) {
        if (stateData->stage == 0)
            stateData->movementMode = 0;
        else
            stateData->movementMode = 1;
        Sabata_RequestMove(actor, 3);
    }
    if (Sabata_GetAttackActivity(actor) == 2)
        Sabata_EndStep(actor, 2);
    actor->base.actionTimer++;
}

void Sabata_ClearCombatEntryTrigger(struct Sabata *actor)
{
    Sabata_TakeStepEntry(actor);
}

void Sabata_WaitForVariantTrigger(struct Sabata *actor)
{
    u32 mask;
    u32 flags;
    if (Sabata_TakeStepEntry(actor)) {
        Sabata_RequestMove(actor, 0xc);
    }
    mask = 1;
    flags = actor->base.actionFlags & mask;
    if (flags == 0) {
        Sabata_StartStep(actor, 0, 0, 0xe);
        Sabata_RequestMove(actor, 1);
    } else
        actor->base.actionTimer++;
}

void SabataState_UpdateTrigger(struct Sabata *actor)
{
    struct Sabata *actorData = actor;
    if (Sabata_TakeStepEntry(actor)) {
        Sabata_RequestMove(actor, 9);
        ActorExtension_ResetState(actorData);
        actorData->hitSpeed = 0x70;
    }
    if (actor->base.actionFinished) {
        Sabata_FinishStep(actor);
    }
    actor->base.actionTimer++;
}

void SabataState_UpdateConditionalTrigger(struct Sabata *actor)
{
    if (Sabata_TakeStepEntry(actor)) {
        Sabata_RequestMove(actor, 10);
    }
    if (Sabata_GetAttackActivity(actor)) {
        Sabata_EndStep(actor, 2);
    } else if (actor->base.actionFinished) {
        Sabata_FinishStep(actor);
    }
    actor->base.actionTimer++;
}
