#include "engine/engine.h"
#include "scene/motion/scene_actor_route.h"
#include "scene/terrain/path.h"
#include "objects/warp_circle/engine_map.h"

u32 Route_Start(struct SceneActorRouteCursor *state, u32 route, u32 mode, u32 point)
{
    struct PathResource *resource = gTerrainMap->routes;
    struct SceneActorRouteDefinition *definition;
    union {
        struct SceneActorRouteDefinition *definition;
        u32 pointCount;
        struct SceneActorRoutePoint *points;
    } record;

    if (route >= resource->count)
        return 0;
    record.definition = &resource->definitions[route];
    definition = record.definition;
    if (!definition->pointCount)
        return 0;
    record.pointCount = record.definition->pointCount;
    if (point >= record.pointCount)
        point = 0;

    record.points = (void *)((u8 *)resource + definition->pointOffset);
    state->unknown0[0] = route;
    state->unknown0[1] = mode;
    state->pointIndex = point;
    state->unknown3 = 0;
    state->definition = definition;
    state->point = &record.points[state->pointIndex];
    return 1;
}
