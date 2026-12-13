#include "scene/actor/scene_actor_behavior.h"
void SceneActorBehavior_CallFindScript(struct RoomActor *actor)
{
    u32 script = (u16)actor->findScript;
    if (script)
        Script_Call(script, NULL);
}
