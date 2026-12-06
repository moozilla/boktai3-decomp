#include "monsters/centipede/centipede_body.h"
#include "scene/actor/scene_actor_reset.h"
#include "engine/math/movement_curve.h"
// Fills trail segments first..last-1 with positions interpolated between two endpoints; called by Centipede_UpdateSegmentPositions

s32 Div(s32, s32);

void Centipede_InterpolateSegmentPositions(struct ChaseActor *actor, struct ContactPosition *from,
                  struct ContactPosition *to, s32 first, s32 last)
{
    struct TentacleBody *trail = actor->base.context;
    struct ContactPosition output, start, end;
    s32 step, index, count, zero, before, range;
    start = *from;
    end = *to;
    range = 1024;
    before = first - 1;
    step = Div(range, last - before);
    count = 0;
    zero = 0;
    for (index = first; index < last; index++) {
        MovementCurve_InterpolatePosition(&output, &start, &end, zero, step * (count + 1), 1, zero);
        trail->segments[index].position = output;
        count++;
    }
}
