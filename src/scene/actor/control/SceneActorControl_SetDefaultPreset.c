#include "scene/actor/scene_actor_control_motion.h"
extern const u8 gSceneActorControlDefaultActions[];
void SceneActorControl_SetDefaultPreset(struct ChaseActor *actor)
{
    actor->base.callbacks284 = (void **)gSceneActorControlDefaultActions;
}
