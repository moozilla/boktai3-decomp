#include "scene/actor/scene_actor_control_motion.h"
static const u8 sSceneActorControlDefaultActions[] = {
    0x89, 0x31, 8, 8, 0x19, 0x31, 8, 8, 0, 0, 0, 0, 0x25, 0x32, 8, 8, 0x55, 0x33, 8, 8};
void SceneActorControl_SetDefaultPreset(struct ChaseActor *actor)
{
    actor->base.callbacks284 = (void **)sSceneActorControlDefaultActions;
}
