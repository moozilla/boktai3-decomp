#include "global.h"
#include "scene/actor/scene_actor_components.h"

u32 SceneBody_SetKeyframeDisplay(struct SceneActorBody *body, struct DisplayKeyframeState *display)
{
    body->keyframeDisplay = display;
    return 1;
}
