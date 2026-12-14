#include "global.h"
#include "monsters/armor/actor_controller.h"
#include "system/game_state/game_state.h"

void Armor_FinalizeDefeat(struct SceneCombatActor *);

/* ARMOR_BEHAVIOR_DEFEAT_BREAK_APART: the defeat in which the Armor falls to pieces. */
void Armor_UpdateAlternateDeathSequence(struct SceneCombatActor *actor)
{
    switch (actor->behaviorPhase) {
        case 0:
            if (actor->action != ARMOR_ACTION_BREAK_APART)
                ActorController_ForceAction(actor, ARMOR_ACTION_BREAK_APART);
            actor->behaviorPhase = 1;
            break;
        case 1:
            if (actor->actionPhase == ARMOR_PHASE_DONE) {
                actor->behaviorPhase = ARMOR_PHASE_DONE;
                Armor_FinalizeDefeat(actor);
            }
            break;
    }
}

void Armor_BehaviorCharge(struct SceneCombatActor *actor)
{
    switch (actor->behaviorPhase) {
        case 0:
            if (DirectionalActor_TryBeginState(actor, ARMOR_ACTION_CHARGE) != 0)
                actor->behaviorPhase = 1;
            break;
        case 1:
            if (actor->actionPhase == ARMOR_PHASE_DONE)
                actor->behaviorPhase = ARMOR_PHASE_DONE;
            break;
    }
}

/* Turn to the cardinal direction of the player, then run (leaving the scatter effect when
 * scatter is set) until a wall stops the Armor. */
void Armor_UpdateFacingAction(struct SceneCombatActor *actor, s32 scatter)
{
    switch (actor->behaviorPhase) {
        case 0: {
            s32 direction = (Math_Atan2(gGameState->positionX - actor->body.position.x,
                                        gGameState->positionZ - actor->body.position.z) +
                             32) &
                            0xc0;
            if (actor->heading != direction) {
                if (ActorController_StartAlternateTurn(actor, direction))
                    actor->behaviorPhase = 1;
                break;
            }
            actor->behaviorPhase = 1;
        }
        case 1:
            if (scatter) {
                if (DirectionalActor_TryBeginState(actor, ARMOR_ACTION_RUN_SCATTER))
                    actor->behaviorPhase = 2;
            } else {
                if (DirectionalActor_TryBeginState(actor, ARMOR_ACTION_RUN))
                    actor->behaviorPhase = 2;
            }
            break;
        case 2:
            if (actor->flags & ARMOR_FLAG_BLOCKED)
                actor->behaviorPhase = ARMOR_PHASE_DONE;
            break;
    }
}

void Armor_BehaviorFaceAndRun(struct SceneCombatActor *actor)
{
    Armor_UpdateFacingAction(actor, 0);
}

void Armor_BehaviorFaceAndRunScatter(struct SceneCombatActor *actor)
{
    Armor_UpdateFacingAction(actor, 1);
}

void Armor_BehaviorApproachScatter(struct SceneCombatActor *actor)
{
    ActorController_UpdateTargetMovement(actor, ARMOR_PACE_NORMAL, ARMOR_GAIT_SCATTER);
}

void Armor_BehaviorApproachTrail(struct SceneCombatActor *actor)
{
    ActorController_UpdateTargetMovement(actor, ARMOR_PACE_FAST, ARMOR_GAIT_TRAIL);
}

struct ContactPackedVector {
    s32 x : 16;
    s32 y : 16;
    s32 z : 16;
};

/* Circle the player: every fourth frame pick a point one eighth of a turn around the player
 * (counterclockwise in behaviorPhase 1, clockwise otherwise), 3072 units out when the Armor is
 * within 512 of the player and 768 when farther, and head for it. When the player is more than
 * about 50/256 of a turn off the heading, turn to face them instead; otherwise strafe.
 * strafePace: 0 normal, 1 fast, 2 faster. */
void Armor_UpdateOffsetTracking(struct SceneCombatActor *actor, s32 strafePace, s32 scatter)
{
    s32 dx = gGameState->positionX - actor->body.position.x;
    s32 dz = gGameState->positionZ - actor->body.position.z;
    s32 heading = Math_Atan2(dx, dz);
    if (actor->flags & ARMOR_FLAG_BLOCKED)
        actor->circleDelay = 120;
    if (!(actor->behaviorCounter & 3)) {
        struct ContactPackedVector goal;
        s32 distance, diagonal, ax, az, sector;
        goal.y = actor->body.position.y;
        ax = dx;
        az = dz;
        if (dx < 0)
            ax = -dx;
        if (dz < 0)
            az = -dz;
        if (ax + az <= 512) {
            distance = 3072;
            diagonal = 2172; /* 3072 / sqrt 2 */
        } else {
            distance = 768;
            diagonal = 543; /* 768 / sqrt 2 */
        }
        if (actor->behaviorPhase == 1) {
            sector = (heading - 7) & 255;
            if (sector <= 31) {
                goal.x = gGameState->positionX + distance;
                goal.z = gGameState->positionZ;
            } else if (sector <= 63) {
                goal.x = gGameState->positionX + diagonal;
                goal.z = gGameState->positionZ + diagonal;
            } else if (sector <= 95) {
                goal.x = gGameState->positionX;
                goal.z = gGameState->positionZ + distance;
            } else if (sector <= 127) {
                goal.x = gGameState->positionX - diagonal;
                goal.z = gGameState->positionZ + diagonal;
            } else if (sector <= 159) {
                goal.x = gGameState->positionX - distance;
                goal.z = gGameState->positionZ;
            } else if (sector <= 191) {
                goal.x = gGameState->positionX - diagonal;
                goal.z = gGameState->positionZ - diagonal;
            } else if (sector <= 223) {
                goal.x = gGameState->positionX;
                goal.z = gGameState->positionZ - distance;
            } else {
                goal.x = gGameState->positionX + diagonal;
                goal.z = gGameState->positionZ - diagonal;
            }
        } else {
            sector = (heading + 7) & 255;
            if (sector <= 31) {
                goal.x = gGameState->positionX + diagonal;
                goal.z = gGameState->positionZ + diagonal;
            } else if (sector <= 63) {
                goal.x = gGameState->positionX;
                goal.z = gGameState->positionZ + distance;
            } else if (sector <= 95) {
                goal.x = gGameState->positionX - diagonal;
                goal.z = gGameState->positionZ + diagonal;
            } else if (sector <= 127) {
                goal.x = gGameState->positionX - distance;
                goal.z = gGameState->positionZ;
            } else if (sector <= 159) {
                goal.x = gGameState->positionX - diagonal;
                goal.z = gGameState->positionZ - diagonal;
            } else if (sector <= 191) {
                goal.x = gGameState->positionX;
                goal.z = gGameState->positionZ - distance;
            } else if (sector <= 223) {
                goal.x = gGameState->positionX + diagonal;
                goal.z = gGameState->positionZ - diagonal;
            } else {
                goal.x = gGameState->positionX + distance;
                goal.z = gGameState->positionZ;
            }
        }
        dx = goal.x - actor->body.position.x;
        dz = goal.z - actor->body.position.z;
        actor->motionHeading = (Math_Atan2(dx, dz) + 16) & -32;
    }
    if (actor->actionReady) {
        if ((u32)(((heading - actor->heading) & 255) - 49) <= 158) {
            heading = (heading + 32) & 192;
            switch (strafePace) {
                case 0:
                    ActorController_StartTurn(actor, heading);
                    break;
                case 1:
                    Armor_StartFastTurn(actor, heading);
                    break;
                case 2:
                    Armor_StartFasterTurn(actor, heading);
                    break;
            }
        } else {
            switch (strafePace) {
                case 0:
                    if (scatter)
                        DirectionalActor_TryBeginState(actor, ARMOR_ACTION_STRAFE_SCATTER);
                    else
                        DirectionalActor_TryBeginState(actor, ARMOR_ACTION_STRAFE);
                    break;
                case 1:
                    DirectionalActor_TryBeginState(actor, ARMOR_ACTION_STRAFE_FAST);
                    break;
                case 2:
                    DirectionalActor_TryBeginState(actor, ARMOR_ACTION_STRAFE_FASTER);
                    break;
            }
        }
    }
}

/* The circling behaviors approach directly while circleDelay runs (after hitting a wall). */
void Armor_BehaviorCircle(struct SceneCombatActor *actor)
{
    if (actor->circleDelay != 0) {
        actor->circleDelay--;
        ActorController_UpdateTargetMovement(actor, ARMOR_PACE_NORMAL, ARMOR_GAIT_PLAIN);
    } else {
        Armor_UpdateOffsetTracking(actor, 0, 0);
    }
}

void Armor_BehaviorCircleScatter(struct SceneCombatActor *actor)
{
    if (actor->circleDelay != 0) {
        actor->circleDelay--;
        ActorController_UpdateTargetMovement(actor, ARMOR_PACE_NORMAL, ARMOR_GAIT_SCATTER);
    } else {
        Armor_UpdateOffsetTracking(actor, 0, 1);
    }
}

void Armor_BehaviorCircleFast(struct SceneCombatActor *actor)
{
    if (actor->circleDelay != 0) {
        actor->circleDelay--;
        ActorController_UpdateTargetMovement(actor, ARMOR_PACE_FAST, ARMOR_GAIT_PLAIN);
    } else {
        Armor_UpdateOffsetTracking(actor, 1, 0);
    }
}

void Armor_BehaviorCircleFaster(struct SceneCombatActor *actor)
{
    if (actor->circleDelay != 0) {
        actor->circleDelay--;
        ActorController_UpdateTargetMovement(actor, ARMOR_PACE_FASTER, ARMOR_GAIT_PLAIN);
    } else {
        Armor_UpdateOffsetTracking(actor, 2, 0);
    }
}

void Armor_StopAndFinishBehavior(struct SceneCombatActor *actor)
{
    DirectionalActor_TryBeginState(actor, ARMOR_ACTION_STAND);
    actor->behaviorPhase = ARMOR_PHASE_DONE;
}

void Armor_BehaviorRetreat(struct SceneCombatActor *actor)
{
    switch (actor->behaviorPhase) {
        case 0:
            if (DirectionalActor_TryBeginState(actor, ARMOR_ACTION_RETREAT) != 0)
                actor->behaviorPhase = 1;
            break;
        case 1:
            if (actor->actionPhase == ARMOR_PHASE_DONE)
                actor->behaviorPhase = ARMOR_PHASE_DONE;
            break;
    }
}
