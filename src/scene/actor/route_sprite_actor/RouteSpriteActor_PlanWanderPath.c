#include "player/player.h"
#include "global.h"

#include "scene/motion/route_sprite_actor.h"
#include "engine/engine.h"
#include "engine/ram.h"
#include "engine/math/monster_particle_random.h"
#include "engine/math/movement_curve.h"
#include "bosses/vanargand/vanargand_parts.h"

extern const s16 gUnk_086149C4[];
s32 Mod(s32, s32);
s32 Div(s32, s32);
u8 *Path_GetPointData(u8 *);

/* One point of the Hermite spline from start to end at parameter t (22.10 fixed point). Points
 * are taken relative to start, so the spline's first point is the zero vector. */
static inline void RouteSpriteActor_CurvePoint(struct ContactPosition *out,
                                               struct ContactPosition *start,
                                               struct ContactPosition *end, s32 tx, s32 tz, s32 t)
{
    struct ContactPosition offset;
    struct ContactPosition from;
    s32 t2, t3, doubleT3, tripleT2, h10, h11;
    s32 scaled, value;
    MovementCurve_SubtractPositions(&offset, start, end);
    ZeroFill8(&from);
    t2 = MovementCurve_TruncateFixed10(t * t);
    t3 = MovementCurve_TruncateFixed10(t2 * t);
    doubleT3 = t3 * 2;
    tripleT2 = t2 * 3;
    h10 = (t3 - 2 * t2 + t) * tz;
    h11 = t3 - t2;
    scaled = ((doubleT3 - tripleT2 + 1) * from.x) * tx;
    value = (tripleT2 - doubleT3) * offset.x;
    value = scaled + value + h10 + h11;
    out->x = start->x + MovementCurve_TruncateFixed10(value);
    scaled = ((doubleT3 - tripleT2 + 1) * from.y) * tx;
    value = (-doubleT3 + tripleT2) * offset.y;
    value = scaled + value + h10 + h11;
    out->y = start->y + MovementCurve_TruncateFixed10(value);
    scaled = ((doubleT3 - tripleT2 + 1) * from.z) * tx;
    value = (-doubleT3 + tripleT2) * offset.z;
    value = scaled + value + h10 + h11;
    out->z = start->z + MovementCurve_TruncateFixed10(value);
}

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
    tx = actor->target.x << 7;
    tz = actor->target.z << 7;

    for (i = 0; i < 12; i++) {
        RouteSpriteActor_CurvePoint(&actor->waypoints[i], &start, &actor->elevatedPosition, tx, tz,
                                    step * (i + 1));
    }

    actor->endpoint = actor->elevatedPosition;
}
