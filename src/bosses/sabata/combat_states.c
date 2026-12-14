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

void SabataStep_Investigate(struct Sabata *actor)
{
    struct Sabata *stateData = actor;
    if (Sabata_TakeStepEntry(actor)) {
        stateData->movementMode = 3;
        stateData->movementTarget = stateData->stimulusPosition;
        Sabata_RequestMove(actor, SABATA_MOVE_EMOTE);
        stateData->targetReached = 0;
    }
    if (actor->base.actionTimer == 30) {
        stateData->movementMode = 3;
        Sabata_RequestMove(actor, SABATA_MOVE_DASH);
    } else if (Sabata_CanSeePlayer(stateData))
        Sabata_EndStep(actor, SABATA_OUTCOME_SAW_PLAYER);
    else if (Sabata_GetHurtKind(actor))
        Sabata_EndStep(actor, SABATA_OUTCOME_HURT);
    else if (actor->base.actionTimer > 60 && Sabata_FindStimulus(stateData) == 1)
        Sabata_EndStep(actor, SABATA_OUTCOME_STIMULUS);
    else if (actor->base.actionTimer > 600 || Sabata_TakeReachedTarget(stateData)) {
        Sabata_FinishStep(actor);
    } else if (actor->base.actionFinished) {
        stateData->movementMode = 3;
        Sabata_RequestMove(actor, SABATA_MOVE_DASH);
    }
    actor->base.actionTimer++;
}

void SabataStep_Alert(struct Sabata *actor)
{
    struct Sabata *stateData = actor;
    if (Sabata_TakeStepEntry(actor)) {
        Sabata_RequestMove(actor, SABATA_MOVE_EMOTE);
    }
    stateData->quickTurnTimer = 600;
    if (actor->base.actionTimer > 30) {
        Sabata_FinishStep(actor);
    }
    actor->base.actionTimer++;
}

void SabataStep_LookAround(struct Sabata *input)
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
    if (Sabata_CanSeePlayer(actor))
        Sabata_EndStep(input, SABATA_OUTCOME_SAW_PLAYER);
    else if (Sabata_GetHurtKind(input))
        Sabata_EndStep(input, SABATA_OUTCOME_HURT);
    else if (input->base.actionTimer > 60 && Sabata_FindStimulus(actor) == 1)
        Sabata_EndStep(input, SABATA_OUTCOME_STIMULUS);
    else if (input->base.actionTimer > 210) {
        Sabata_FinishStep(input);
    }
    if (actor->stage == 2)
        result = Sabata_LookAround(input, input->base.actionTimer, 30, 30, 1);
    else
        result = Sabata_LookAround(input, input->base.actionTimer, 30, 30, 0);
    if (result) {
        Sabata_RequestMove(input, SABATA_MOVE_EMOTE_2);
    }
    input->base.actionTimer++;
}

void SabataStep_LayHazards(struct Sabata *actor)
{
    struct Sabata *path = actor;
    if (Sabata_TakeStepEntry(actor)) {
        path->movementMode = 3;
        path->pathId = (RandomValue() >> 8) & 3;
        path->pointId = Mod(RandomValue(), 5);
        Path_GetPointPositionById(&path->movementTarget, path->pathId,
                                  path->pointId);
        Sabata_RequestMove(actor, SABATA_MOVE_DASH);
        path->attackFlags |= 2;
    }
    if (Sabata_GetHurtKind(actor))
        Sabata_EndStep(actor, SABATA_OUTCOME_HURT);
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
            Sabata_RequestMove(actor, SABATA_MOVE_DASH);
        } else {
            path->movementMode = 3;
            Sabata_RequestMove(actor, SABATA_MOVE_DASH);
        }
    }
}

void SabataStep_Frost(struct Sabata *actor)
{
    struct Sabata *stateData = actor;
    if (Sabata_TakeStepEntry(actor)) {
        Sabata_RequestMove(actor, SABATA_MOVE_FROST);
    }
    if (Sabata_GetHurtKind(actor)) {
        Sabata_EndStep(actor, SABATA_OUTCOME_HURT);
        stateData->attackFlags |= 1;
    } else if (actor->base.actionTimer > 600) {
        Sabata_FinishStep(actor);
    }
    actor->base.actionTimer++;
}

void SabataStep_Summon(struct Sabata *actor)
{
    if (Sabata_TakeStepEntry(actor)) {
        Sabata_RequestMove(actor, SABATA_MOVE_SUMMON);
    }
    if (actor->base.actionFinished == 1) {
        actor->base.actionAnimation = SABATA_MOVE_STAND;
        Sabata_FinishStep(actor);
    }
    actor->base.actionTimer++;
}

void SabataStep_Shoot(struct Sabata *actor)
{
    struct Sabata *stateData = actor;
    if (Sabata_TakeStepEntry(actor)) {
        Sabata_RequestMove(actor, SABATA_MOVE_SHOOT);
    } else if (actor->base.actionFinished == 1) {
        if (stateData->playerSeen)
            Sabata_EndStep(actor, SABATA_OUTCOME_SAW_PLAYER);
        else {
            Sabata_FinishStep(actor);
        }
    }
    actor->base.actionTimer++;
}

void SabataStep_SpinAttack(struct Sabata *actor)
{
    struct Sabata *stateData = actor;
    if (Sabata_TakeStepEntry(actor)) {
        stateData->movementMode = 3;
        Sabata_FindPointBesidePlayer(stateData, &stateData->movementTarget);
        Sabata_RequestMove(actor, SABATA_MOVE_DASH);
    } else if (actor->base.actionTimer < 60 && actor->base.playerDistances[0] > 0x10000) {
        if (actor->base.actionFinished == 1) {
            stateData->movementMode = 3;
            Sabata_FindPointBesidePlayer(stateData, &stateData->movementTarget);
            Sabata_RequestMove(actor, SABATA_MOVE_DASH);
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
        Sabata_RequestMove(actor, SABATA_MOVE_SPIN);
    }
    if (Sabata_GetHurtKind(actor) == 2)
        Sabata_EndStep(actor, SABATA_OUTCOME_HURT);
    actor->base.actionTimer++;
}

void Sabata_ClearStepEntry(struct Sabata *actor)
{
    Sabata_TakeStepEntry(actor);
}

void SabataReaction_KnockbackRelocate(struct Sabata *actor)
{
    u32 mask;
    u32 flags;
    if (Sabata_TakeStepEntry(actor)) {
        Sabata_RequestMove(actor, SABATA_MOVE_KNOCKBACK);
    }
    mask = 1;
    flags = actor->base.actionFlags & mask;
    if (flags == 0) {
        Sabata_StartStep(actor, SABATA_MODE_AI, 0, SABATA_STEP_RELOCATE);
        Sabata_RequestMove(actor, SABATA_MOVE_STAND);
    } else
        actor->base.actionTimer++;
}

void SabataStep_Stagger(struct Sabata *actor)
{
    struct Sabata *actorData = actor;
    if (Sabata_TakeStepEntry(actor)) {
        Sabata_RequestMove(actor, SABATA_MOVE_STAGGER);
        Sabata_ClearPendingHit(actorData);
        actorData->hitSpeed = 0x70;
    }
    if (actor->base.actionFinished) {
        Sabata_FinishStep(actor);
    }
    actor->base.actionTimer++;
}

void SabataStep_Dazed(struct Sabata *actor)
{
    if (Sabata_TakeStepEntry(actor)) {
        Sabata_RequestMove(actor, SABATA_MOVE_DAZED);
    }
    if (Sabata_GetHurtKind(actor)) {
        Sabata_EndStep(actor, SABATA_OUTCOME_HURT);
    } else if (actor->base.actionFinished) {
        Sabata_FinishStep(actor);
    }
    actor->base.actionTimer++;
}
