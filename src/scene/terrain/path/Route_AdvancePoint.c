#include "engine/engine.h"
#include "scene/motion/scene_actor_route.h"

u32 Route_AdvancePoint(struct SceneActorRouteCursor *cursor)
{
    u8 *bank;
    cursor->pointIndex++;
    if (cursor->pointIndex >= cursor->definition->pointCount)
        cursor->pointIndex = 0;
    cursor->waitTimer = 0;
    bank = gTerrainMap->routes;
    cursor->point =
        (struct SceneActorRoutePoint *)(bank + cursor->definition->pointOffset +
                                        cursor->pointIndex * sizeof(struct SceneActorRoutePoint));
    return 1;
}
