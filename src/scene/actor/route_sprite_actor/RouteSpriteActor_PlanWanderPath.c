#include "player/player.h"
#include "global.h"

#include "scene/motion/route_sprite_actor.h"
#include "engine/engine.h"
#include "engine/ram.h"
#include "engine/math/monster_particle_random.h"
#include "engine/math/movement_curve.h"
#include "bosses/vanargand/vanargand_parts.h"

extern s16 gSineTable[];
s32 Mod(s32, s32);
s32 Div(s32, s32);
u8 *Path_GetPointData(u8 *);

void RouteSpriteActor_PlanWanderPath(struct RouteSpriteActor *actor)
{
    struct RouteSpriteRoute *route = &actor->route;
    struct ContactPosition polar;
    struct ContactPosition start;
    struct ContactPosition delta;
    s32 step, tx, tz, i;
    s32 radius;
    u8 index;
    s16 angle;

    index = Mod(ParticleRandom_ReadSample(gRandomTable), route->resource->pointCount);
    if (index == route->index) {
        index = Mod(index + 1, route->resource->pointCount);
    }
    route->index = index;
    route->ended = 0;
    route->current =
        (const struct RouteSpriteRoutePoint *)Path_GetPointData((u8 *)route->resource) +
        route->index;

    MovementCurve_SubtractPositions(&delta, (void *)&gPlayers[0]->position,
                                    &actor->sprite.position);
    actor->elevatedPosition = *(struct ContactPosition *)&gPlayers[0]->position;
    actor->prepared = 0;

    angle = ParticleRandom_ReadSample(gRandomTable) & 255;
    radius = ParticleRandom_ReadSample(gRandomTable) & 255;
    Vanargand_MakeRadialVector(&polar, angle, radius - 0x80);
    actor->elevatedPosition.x += polar.x;
    actor->elevatedPosition.z += polar.z;

    start = actor->sprite.position;
    start.y = 0;
    actor->elevatedPosition.y = 0;

    step = Div(0x400, 12);
    tx = MovementCurve_OffsetWeight(actor->target.x);
    tz = MovementCurve_OffsetWeight(actor->target.z);

    for (i = 0; i < 12; i++) {
        MovementCurve_InterpolatePosition(&actor->waypoints[i], &start, &actor->elevatedPosition,
                                          tx, step * (i + 1), 1, tz);
    }

    actor->endpoint = actor->elevatedPosition;
}
