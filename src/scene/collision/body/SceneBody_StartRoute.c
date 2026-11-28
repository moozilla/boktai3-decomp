#include "global.h"
#include "scene/actor/scene_actor_components.h"

void Route_Start(void *, u8, u8, u8);

u32 SceneBody_StartRoute(struct SceneActorBody *body, void *route, u8 b, u8 c, u8 d)
{
    body->currentRoute = route;
    Route_Start(route, b, c, d);
    return 1;
}
