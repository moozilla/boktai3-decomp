#include "global.h"
#include "scene/actor/scene_actor_components.h"

u32 SceneBody_SetPositionTarget(struct SceneActorBody *body, u32 target)
{
    body->field24 = target;
    return 1;
}
