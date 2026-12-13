#include "global.h"
#include "link/session/room_actor.h"
#include "monsters/chase_actor.h"
void CentipedeBody_UpdateSpiral(struct ChaseActor *);
void CentipedeBody_ReturnToCellCenter(struct ChaseActor *);
void CentipedeBody_ApproachWaypoint(struct ChaseActor *);
void SceneActorRoute_UpdateTimedPhase(struct ChaseActor *);
void Centipede_UpdateKnockback(struct ChaseActor *);
void Centipede_UpdateKnockbackSlide(struct ChaseActor *);
void SceneActorPlacement_UpdateFlaggedResponse(struct ChaseActor *);
void CentipedeBody_UpdateRetreat(struct ChaseActor *);
void CentipedeBody_UpdatePursuit(struct ChaseActor *);
void SceneActorReaction_UpdateRouteRecovery(struct ChaseActor *);
void SceneActorRoute_UpdateDelayedEntry(struct ChaseActor *);
void SceneActorControl_UpdateContactWait(struct ChaseActor *);
static void *sCentipedeBodyActionHandlers[] = {
    CentipedeBody_UpdateSpiral,
    CentipedeBody_ReturnToCellCenter,
    CentipedeBody_ApproachWaypoint,
    SceneActorRoute_UpdateTimedPhase,
    Centipede_UpdateKnockback,
    Centipede_UpdateKnockbackSlide,
    SceneActorPlacement_UpdateFlaggedResponse,
    CentipedeBody_UpdateRetreat,
    CentipedeBody_UpdatePursuit,
    SceneActorReaction_UpdateRouteRecovery,
    SceneActorRoute_UpdateDelayedEntry,
    SceneActorControl_UpdateContactWait,
};
void CentipedeBody_InitBehaviorTable(struct RoomActor *actor)
{
    actor->actionCallbacks = sCentipedeBodyActionHandlers;
}
