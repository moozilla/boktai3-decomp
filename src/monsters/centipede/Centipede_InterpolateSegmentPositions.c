#include "monsters/centipede/centipede_body.h"
#include "scene/actor/scene_actor_reset.h"
#include "engine/math/movement_curve.h"
/* Fill the trail's intermediate segments between the two endpoints. */

s32 Div(s32, s32);

void Centipede_InterpolateSegmentPositions(struct ChaseActor *actor, struct ContactPosition *from,
                                           struct ContactPosition *to, s32 first, s32 last)
{
    struct TentacleBody *trail = actor->base.context;
    struct ContactPosition position, start, end;
    s32 step, index, sample, before, range;
    start = *from;
    end = *to;
    range = 1024;
    before = first - 1;
    step = Div(range, last - before);
    sample = 0;
    for (index = first; index < last; index++) {
        s32 fraction = step * (sample + 1);
        MovementCurve_InterpolatePosition(&position, &start, &end, MovementCurve_OffsetWeight(0),
                                          fraction, 1, MovementCurve_OffsetWeight(0));
        trail->segments[index].position = position;
        sample++;
    }
}
