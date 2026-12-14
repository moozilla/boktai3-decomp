#include "bosses/sabata/sabata_combat_states.h"

static inline s32 GetPulseTrigger(struct Sabata *sabata, u8 **trigger)
{
    *trigger = &sabata->base.actionEnter;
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

/* AI step: Emote, then route to the noise or light that drew him (stimulusPosition); gives up after 10 seconds. */
void SabataStep_Investigate(struct Sabata *sabata)
{
    struct Sabata *stateData = sabata;
    if (Sabata_TakeStepEntry(sabata)) {
        stateData->movementMode = SABATA_MOVEMENT_ROUTE;
        stateData->movementTarget = stateData->stimulusPosition;
        Sabata_RequestMove(sabata, SABATA_MOVE_EMOTE);
        stateData->targetReached = 0;
    }
    if (sabata->base.actionTimer == 30) {
        stateData->movementMode = SABATA_MOVEMENT_ROUTE;
        Sabata_RequestMove(sabata, SABATA_MOVE_DASH);
    } else if (Sabata_CanSeePlayer(stateData))
        Sabata_EndStep(sabata, SABATA_OUTCOME_SAW_PLAYER);
    else if (Sabata_GetHurtKind(sabata))
        Sabata_EndStep(sabata, SABATA_OUTCOME_HURT);
    else if (sabata->base.actionTimer > 60 && Sabata_FindStimulus(stateData) == 1)
        Sabata_EndStep(sabata, SABATA_OUTCOME_STIMULUS);
    else if (sabata->base.actionTimer > 600 || Sabata_TakeReachedTarget(stateData)) {
        Sabata_FinishStep(sabata);
    } else if (sabata->base.actionFinished) {
        stateData->movementMode = SABATA_MOVEMENT_ROUTE;
        Sabata_RequestMove(sabata, SABATA_MOVE_DASH);
    }
    sabata->base.actionTimer++;
}

/* AI step: Emote for half a second and keep quick turns on for the next 10 seconds. */
void SabataStep_Alert(struct Sabata *sabata)
{
    struct Sabata *stateData = sabata;
    if (Sabata_TakeStepEntry(sabata)) {
        Sabata_RequestMove(sabata, SABATA_MOVE_EMOTE);
    }
    stateData->quickTurnTimer = 600;
    if (sabata->base.actionTimer > 30) {
        Sabata_FinishStep(sabata);
    }
    sabata->base.actionTimer++;
}

/* AI step: Stand and look around for 3.5 seconds, emoting at each turn. */
void SabataStep_LookAround(struct Sabata *sabata)
{
    struct Sabata *actor;
    u8 *trigger;
    s32 result;
    actor = sabata;
    if (GetPulseTrigger(sabata, &trigger)) {
        actor = (struct Sabata *)(trigger - (&sabata->base.actionEnter - (u8 *)sabata));
        actor->base.actionEnter = 0;
        sabata->base.actionFinished = 0;
    }
    if (Sabata_CanSeePlayer(actor))
        Sabata_EndStep(sabata, SABATA_OUTCOME_SAW_PLAYER);
    else if (Sabata_GetHurtKind(sabata))
        Sabata_EndStep(sabata, SABATA_OUTCOME_HURT);
    else if (sabata->base.actionTimer > 60 && Sabata_FindStimulus(actor) == 1)
        Sabata_EndStep(sabata, SABATA_OUTCOME_STIMULUS);
    else if (sabata->base.actionTimer > 210) {
        Sabata_FinishStep(sabata);
    }
    if (actor->stage == 2)
        result = Sabata_LookAround(sabata, sabata->base.actionTimer, 30, 30, 1);
    else
        result = Sabata_LookAround(sabata, sabata->base.actionTimer, 30, 30, 0);
    if (result) {
        Sabata_RequestMove(sabata, SABATA_MOVE_EMOTE_2);
    }
    sabata->base.actionTimer++;
}

/* AI step: Dash through three points of a random route, leaving a proximity hazard at each (stage 1). */
void SabataStep_LayHazards(struct Sabata *sabata)
{
    struct Sabata *path = sabata;
    if (Sabata_TakeStepEntry(sabata)) {
        path->movementMode = SABATA_MOVEMENT_ROUTE;
        path->pathId = (RandomValue() >> 8) & 3;
        path->pointId = Mod(RandomValue(), 5);
        Path_GetPointPositionById(&path->movementTarget, path->pathId,
                                  path->pointId);
        Sabata_RequestMove(sabata, SABATA_MOVE_DASH);
        path->attackFlags |= SABATA_ATTACK_HAZARD_RUN;
    }
    if (Sabata_GetHurtKind(sabata))
        Sabata_EndStep(sabata, SABATA_OUTCOME_HURT);
    if (sabata->base.actionFinished == 1) {
        if (Sabata_TakeReachedTarget(path)) {
            path->pointId++;
            if (++sabata->base.actionTimer > 3) {
                Sabata_FinishStep(sabata);
            } else
                AnimatedHazard_CreateProximity(&sabata->base.body.position, path->hazardParameter, 800,
                                               60);
            Path_GetPointPositionById(&path->movementTarget, path->pathId,
                                      path->pointId);
            path->movementMode = SABATA_MOVEMENT_ROUTE;
            Sabata_RequestMove(sabata, SABATA_MOVE_DASH);
        } else {
            path->movementMode = SABATA_MOVEMENT_ROUTE;
            Sabata_RequestMove(sabata, SABATA_MOVE_DASH);
        }
    }
}

/* AI step: Cast the frost area for up to 10 seconds; a hit ends it (and marks the cry for the knockback). */
void SabataStep_Frost(struct Sabata *sabata)
{
    struct Sabata *stateData = sabata;
    if (Sabata_TakeStepEntry(sabata)) {
        Sabata_RequestMove(sabata, SABATA_MOVE_FROST);
    }
    if (Sabata_GetHurtKind(sabata)) {
        Sabata_EndStep(sabata, SABATA_OUTCOME_HURT);
        stateData->attackFlags |= 1;
    } else if (sabata->base.actionTimer > 600) {
        Sabata_FinishStep(sabata);
    }
    sabata->base.actionTimer++;
}

/* AI step: Play the summon move to its end (stage 2). */
void SabataStep_Summon(struct Sabata *sabata)
{
    if (Sabata_TakeStepEntry(sabata)) {
        Sabata_RequestMove(sabata, SABATA_MOVE_SUMMON);
    }
    if (sabata->base.actionFinished == 1) {
        sabata->base.actionAnimation = SABATA_MOVE_STAND;
        Sabata_FinishStep(sabata);
    }
    sabata->base.actionTimer++;
}

/* AI step: Fire the projectile volley; ends as SAW_PLAYER if he saw the player meanwhile. */
void SabataStep_Shoot(struct Sabata *sabata)
{
    struct Sabata *stateData = sabata;
    if (Sabata_TakeStepEntry(sabata)) {
        Sabata_RequestMove(sabata, SABATA_MOVE_SHOOT);
    } else if (sabata->base.actionFinished == 1) {
        if (stateData->playerSeen)
            Sabata_EndStep(sabata, SABATA_OUTCOME_SAW_PLAYER);
        else {
            Sabata_FinishStep(sabata);
        }
    }
    sabata->base.actionTimer++;
}

/* AI step: Dash beside the player (for up to a second while farther than 256), then spin; in stages 1 and 2 the spin chases the player. */
void SabataStep_SpinAttack(struct Sabata *sabata)
{
    struct Sabata *stateData = sabata;
    if (Sabata_TakeStepEntry(sabata)) {
        stateData->movementMode = SABATA_MOVEMENT_ROUTE;
        Sabata_FindPointBesidePlayer(stateData, &stateData->movementTarget);
        Sabata_RequestMove(sabata, SABATA_MOVE_DASH);
    } else if (sabata->base.actionTimer < 60 && sabata->base.playerDistances[0] > 0x10000) {
        if (sabata->base.actionFinished == 1) {
            stateData->movementMode = SABATA_MOVEMENT_ROUTE;
            Sabata_FindPointBesidePlayer(stateData, &stateData->movementTarget);
            Sabata_RequestMove(sabata, SABATA_MOVE_DASH);
        }
    } else if (sabata->base.actionState == 3) {
        if (sabata->base.actionFinished == 1) {
            Sabata_FinishStep(sabata);
        }
    } else if (sabata->base.actionFinished == 1) {
        if (stateData->stage == 0)
            stateData->movementMode = SABATA_MOVEMENT_FREE;
        else
            stateData->movementMode = SABATA_MOVEMENT_CHASE;
        Sabata_RequestMove(sabata, SABATA_MOVE_SPIN);
    }
    if (Sabata_GetHurtKind(sabata) == 2)
        Sabata_EndStep(sabata, SABATA_OUTCOME_HURT);
    sabata->base.actionTimer++;
}

void Sabata_ClearStepEntry(struct Sabata *sabata)
{
    Sabata_TakeStepEntry(sabata);
}

void SabataReaction_KnockbackRelocate(struct Sabata *sabata)
{
    u32 mask;
    u32 flags;
    if (Sabata_TakeStepEntry(sabata)) {
        Sabata_RequestMove(sabata, SABATA_MOVE_KNOCKBACK);
    }
    mask = 1;
    flags = sabata->base.actionFlags & mask;
    if (flags == 0) {
        Sabata_StartStep(sabata, SABATA_MODE_AI, 0, SABATA_STEP_RELOCATE);
        Sabata_RequestMove(sabata, SABATA_MOVE_STAND);
    } else
        sabata->base.actionTimer++;
}

void SabataStep_Stagger(struct Sabata *sabata)
{
    struct Sabata *actorData = sabata;
    if (Sabata_TakeStepEntry(sabata)) {
        Sabata_RequestMove(sabata, SABATA_MOVE_STAGGER);
        Sabata_ClearPendingHit(actorData);
        actorData->hitSpeed = 0x70;
    }
    if (sabata->base.actionFinished) {
        Sabata_FinishStep(sabata);
    }
    sabata->base.actionTimer++;
}

void SabataStep_Dazed(struct Sabata *sabata)
{
    if (Sabata_TakeStepEntry(sabata)) {
        Sabata_RequestMove(sabata, SABATA_MOVE_DAZED);
    }
    if (Sabata_GetHurtKind(sabata)) {
        Sabata_EndStep(sabata, SABATA_OUTCOME_HURT);
    } else if (sabata->base.actionFinished) {
        Sabata_FinishStep(sabata);
    }
    sabata->base.actionTimer++;
}
