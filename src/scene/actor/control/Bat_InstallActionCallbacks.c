#include "scene/actor/scene_actor_control_motion.h"
void Bat_UpdateRoost(struct ChaseActor *);
void Bat_TurnToHeading(struct ChaseActor *);
void Bat_UpdateTakeOff(struct ChaseActor *);
void Bat_UpdateRandomDrift(struct ChaseActor *);
static void *sSceneActorControlDefaultActions[] = {
    Bat_UpdateRoost, Bat_TurnToHeading, NULL, Bat_UpdateTakeOff, Bat_UpdateRandomDrift,
};
void Bat_InstallActionCallbacks(struct ChaseActor *actor)
{
    actor->base.actionCallbacks = sSceneActorControlDefaultActions;
}
