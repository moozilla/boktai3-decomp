#include "global.h"
#include "scene/actor/scene_actor_components.h"

void Route_Start(void *, u8, u8, u8);

u32 SceneBody_StartRoute(struct SceneActorBody *body, void *route, u8 routeId, u8 parameter, u8 point)
{
    body->currentRoute = route;
    Route_Start(route, routeId, parameter, point);
    return 1;
}
