#include "engine/engine.h"
#include "scene/motion/scene_actor_route.h"
#include "scene/terrain/path.h"
#include "objects/warp_circle/engine_map.h"

u32 Route_Start(struct SceneActorRouteCursor *state, u32 route, u32 mode, u32 point)
{
    struct PathResource *resource = gTerrainMap->routes;
    struct SceneActorRouteDefinition *definition;
    u8 *cursor;
    struct SceneActorRoutePoint *points;

    if (route >= resource->count)
        return 0;

    definition = &resource->definitions[route];
    cursor = &definition->pointCount;
    if (!*cursor)
        return 0;
    if (point >= *cursor)
        point = 0;

    /* Point offsets are relative to the start of the path resource. */
    cursor = (u8 *)resource;
    cursor += definition->pointOffset;
    points = (void *)cursor;
    state->unknown0[0] = route;
    state->unknown0[1] = mode;
    state->pointIndex = point;
    state->unknown3 = 0;
    state->definition = definition;
    state->point = &points[state->pointIndex];
    return 1;
}
