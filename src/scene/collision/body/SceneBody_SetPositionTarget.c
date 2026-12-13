#include "global.h"
#include "scene/actor/scene_actor_components.h"

u32 SceneBody_SetPositionLink(struct SceneActorBody *body, u32 target)
{
    body->positionLink = target;
    return 1;
}
