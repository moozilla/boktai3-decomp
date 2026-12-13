#include "scene/actor/scene_actor_control_motion.h"
void SceneActorControl_UpdatePersistentPhase(struct ChaseActor *);
void SceneActorControl_BeginSavedHeadingPhase(struct ChaseActor *);
void SceneActorControl_UpdateShadowReturnPhase(struct ChaseActor *);
void SceneActorControl_TickRandomMotion(struct ChaseActor *);
static void *sSceneActorControlDefaultActions[] = {
    SceneActorControl_UpdatePersistentPhase,
    SceneActorControl_BeginSavedHeadingPhase,
    NULL,
    SceneActorControl_UpdateShadowReturnPhase,
    SceneActorControl_TickRandomMotion,
};
void SceneActorControl_SetDefaultPreset(struct ChaseActor *actor)
{
    actor->base.actionCallbacks = sSceneActorControlDefaultActions;
}
