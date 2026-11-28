#include "global.h"
#include "scene/actor/scene_actor_components.h"

void SceneBody_ClearMovementProbe(struct SceneActorBody *body)
{
    body->movementProbe = NULL;
}
