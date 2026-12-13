#include "scene/actor/scene_actor_behavior.h"
void SceneActorBehavior_CallActionScript(struct RoomActor *actor)
{
    u32 script = (u16)actor->actionScript;
    if (script)
        Script_Call(script, NULL);
}
