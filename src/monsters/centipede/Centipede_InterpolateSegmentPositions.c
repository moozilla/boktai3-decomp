#include "monsters/centipede/centipede_body.h"
#include "scene/actor/scene_actor_reset.h"
#include "engine/math/movement_curve.h"

s32 Div(s32, s32);

/* Fill [first, last). At the front of the trail, the head is anchor -1.
 * A gap of one segment has two intervals and the sample belongs halfway. */
void Centipede_InterpolateSegmentPositions(struct ChaseActor *actor, struct ContactPosition *from,
                                           struct ContactPosition *to, s32 first, s32 last)
{
    struct TentacleBody *trail = actor->base.context;
    struct ContactPosition output, start, end;
    s32 step, index, sample, zero, leftAnchor, range;

    start = *from;
    end = *to;
    range = 1024;
    leftAnchor = first - 1;
    step = Div(range, last - leftAnchor);
    sample = 0;
    /* The starting tangent and sway are both zero for a gap. */
    zero = 0;
    for (index = first; index < last; index++) {
        MovementCurve_InterpolatePosition(&output, &start, &end, zero, step * (sample + 1), 1,
                                          zero);
        trail->segments[index].sprite.position = output;
        sample++;
    }
}
