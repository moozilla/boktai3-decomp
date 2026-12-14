#include "bosses/sabata/sabata_state_commands.h"
#include "scene/motion/scene_facing.h"

void Sabata_EndStep(struct Sabata *sabata, s32 phase)
{
    sabata->lastStep = sabata->base.actionPhase;
    sabata->stepOutcome = phase;
}

static inline void update_facing(struct Sabata *sabata, u8 *facingDirection)
{
    sabata->base.animationFacing4 = SceneFacing_FourWay(*facingDirection);
    sabata->base.animationFacing8 = SceneFacing_EightWay(*facingDirection);
}

s32 Sabata_LookAround(struct Sabata *sabata, s32 frame, s32 start, s32 period, s32 mode)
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
                direction = &sabata->base.body.direction;
                *direction += 32;
            } else {
                direction = &sabata->base.body.direction;
                *direction -= 32;
            }
            update_facing(sabata, direction);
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
                direction = &sabata->base.body.direction;
                *direction += 32;
            } else {
                direction = &sabata->base.body.direction;
                *direction -= 32;
            }
            update_facing(sabata, direction);
            break;
        }
    }
    Sabata_RequestMove(sabata, SABATA_MOVE_STAND);
    return 0;
}

s32 Sabata_CheckDefeat(struct Sabata *sabata)
{
    s32 result;
    u32 mask;
    sabata->base.vulnerable = 1;
    if (sabata->base.health <= 0) {
        u32 mask = 2;
        sabata->base.actionFlags |= mask;
        Sabata_RequestMove(sabata, SABATA_MOVE_DEFEAT);
    }
    sabata->base.vulnerable = 0;
    mask = 2;
    if (!(sabata->base.actionFlags & mask))
        result = 0;
    else {
        Sabata_StartStep(sabata, SABATA_MODE_REACTION, 0, SABATA_REACTION_DEFEAT);
        result = 1;
    }
    return result;
}

/* AI step: Stand for a second; ends early on seeing or being hurt by the player. */
void SabataStep_Wait(struct Sabata *sabata)
{
    struct Sabata *actor = sabata;
    if (Sabata_TakeStepEntry(sabata)) {
        Sabata_RequestMove(sabata, SABATA_MOVE_STAND);
    }
    if (Sabata_CanSeePlayer(actor))
        Sabata_EndStep(sabata, SABATA_OUTCOME_SAW_PLAYER);
    else if (Sabata_GetHurtKind(sabata))
        Sabata_EndStep(sabata, SABATA_OUTCOME_HURT);
    else if (sabata->base.actionTimer > 60) {
        Sabata_FinishStep(sabata);
    }
    sabata->base.actionTimer++;
}

static inline s32 RandomValue(void)
{
    u32 offset;
    gRandomIndex = (gRandomIndex + 1) & 0x3ff;
    offset = gRandomIndex * 2;
    return *(u16 *)(offset + (u32)gRandomTable);
}

/* AI step: Dash along a random waypoint of one of the four routes, looking around between dashes. */
void SabataStep_Patrol(struct Sabata *sabata)
{
    struct Sabata *actor = sabata;
    s32 duration;
    s32 result;
    u32 state;
    if (Sabata_TakeStepEntry(actor)) {
        actor->pathId = (RandomValue() >> 8) & 3;
        if (Path_PickRandomPoint(&actor->movementTarget, actor->pathId) >= 0)
            actor->movementMode = SABATA_MOVEMENT_ROUTE;
        state = SABATA_MOVE_DASH;
        sabata->base.actionAnimation = state;
    }
    duration = actor->quickTurn == 1 ? 20 : 60;
    if (Sabata_CanSeePlayer(actor))
        Sabata_EndStep(sabata, SABATA_OUTCOME_SAW_PLAYER);
    else if (Sabata_GetHurtKind(sabata))
        Sabata_EndStep(sabata, SABATA_OUTCOME_HURT);
    else if (Sabata_FindStimulus(actor) == 1)
        Sabata_EndStep(sabata, SABATA_OUTCOME_STIMULUS);
    if (actor->stage == 2)
        result = Sabata_LookAround(sabata, sabata->base.actionTimer, duration, duration, 1);
    else
        result = Sabata_LookAround(sabata, sabata->base.actionTimer, duration, duration, 0);
    if (result) {
        Sabata_FinishStep(sabata);
    }
    sabata->base.actionTimer++;
}

/* AI step: Route to where the player was last seen and look around there. */
void SabataStep_Search(struct Sabata *sabata)
{
    struct Sabata *actor = sabata;
    s32 result;
    u32 state;
    if (Sabata_TakeStepEntry(sabata)) {
        if (!Sabata_RouteTo(actor, &actor->lastSeenPlayerPosition)) {
            Sabata_FinishStep(sabata);
            sabata->base.actionAnimation = SABATA_MOVE_STAND;
            return;
        }
        actor->movementMode = SABATA_MOVEMENT_ROUTE;
        actor->movementTarget = actor->lastSeenPlayerPosition;
        state = SABATA_MOVE_DASH;
        sabata->base.actionAnimation = state;
    }
    if (Sabata_CanSeePlayer(actor))
        Sabata_EndStep(sabata, SABATA_OUTCOME_SAW_PLAYER);
    else if (Sabata_GetHurtKind(sabata))
        Sabata_EndStep(sabata, SABATA_OUTCOME_HURT);
    else if (sabata->base.actionTimer > 60 && Sabata_FindStimulus(actor) == 1)
        Sabata_EndStep(sabata, SABATA_OUTCOME_STIMULUS);
    if (actor->stage == 2)
        result = Sabata_LookAround(sabata, sabata->base.actionTimer, 30, 10, 1);
    else
        result = Sabata_LookAround(sabata, sabata->base.actionTimer, 30, 10, 0);
    if (result) {
        Sabata_FinishStep(sabata);
    }
    sabata->base.actionTimer++;
}

/* AI step: Dash to a clear point away from the direction of the last hit. */
void SabataStep_Retreat(struct Sabata *sabata)
{
    struct Sabata *actor = sabata;
    u32 state;
    if (Sabata_TakeStepEntry(sabata)) {
        actor->movementMode = SABATA_MOVEMENT_ROUTE;
        Sabata_FindClearPointAround(actor, &actor->movementTarget, (actor->hitDirection + 128) & 255);
        state = SABATA_MOVE_DASH;
        sabata->base.actionAnimation = state;
    }
    if (Sabata_TakeReachedTarget(actor)) {
        Sabata_FinishStep(sabata);
        sabata->base.actionAnimation = SABATA_MOVE_STAND;
    } else if (sabata->base.actionFinished) {
        Sabata_FinishStep(sabata);
        sabata->base.actionAnimation = SABATA_MOVE_STAND;
    }
}

/* AI step: Dash to a random route point; reaching it ends the step as finished. */
void SabataStep_Relocate(struct Sabata *sabata)
{
    struct Sabata *actor = sabata;
    u32 nextState;
    u32 state;
    u8 *done;
    if (Sabata_TakeStepEntry(sabata)) {
        actor->movementMode = SABATA_MOVEMENT_ROUTE;
        Sabata_PickRandomPathPoint(actor, &actor->movementTarget);
        actor->targetReached = 0;
        state = SABATA_MOVE_DASH;
        sabata->base.actionAnimation = state;
    }
    if (Sabata_GetHurtKind(sabata))
        Sabata_EndStep(sabata, SABATA_OUTCOME_HURT);
    else if (Sabata_TakeReachedTarget(actor)) {
        sabata->lastStep = sabata->base.actionPhase;
        done = &sabata->stepDone;
        nextState = SABATA_MOVE_STAND;
        *done = 1;
        sabata->stepOutcome = 0;
        goto setState;
    } else if (sabata->base.actionFinished) {
        actor->movementMode = SABATA_MOVEMENT_ROUTE;
        nextState = SABATA_MOVE_DASH;
    setState:
        sabata->base.actionAnimation = nextState;
    }
}
