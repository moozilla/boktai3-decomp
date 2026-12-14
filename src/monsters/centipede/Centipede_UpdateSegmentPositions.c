#include "global.h"
#include "monsters/centipede/centipede_body.h"

s32 Div(s32, s32);
void Centipede_TargetMarkedSegment(struct ChaseActor *);
void Centipede_UpdateSegmentHeadings(struct RoomActor *);
void Centipede_InterpolateSegmentPositions(struct ChaseActor *actor, struct ContactPosition *from,
                                           struct ContactPosition *to, s32 first, s32 last);

static inline u8 Centipede_SegmentHasStatus(struct TentacleAnimationSegment *segment, u32 mask)
{
    if (segment->animation.status & mask)
        return 1;
    return 0;
}

static inline void Centipede_Difference(struct ContactPosition *difference,
                                        struct ContactPosition *a, struct ContactPosition *b)
{
    difference->x = a->x - b->x;
    difference->y = a->y - b->y;
    difference->z = a->z - b->z;
}

static inline s32 Centipede_LengthSquared(struct ContactPosition *v)
{
    s32 x = v->x;
    s32 sum = x * x;
    s32 y = v->y;
    sum += y * y;
    {
        s32 z = v->z;
        sum += z * z;
    }
    return sum;
}

/* Move the segments that follow the trail (TENTACLE_SEGMENT_FOLLOWS_TRAIL) a 1/divisor step
 * toward their targets when farther than sqrt(threshold), then close the gaps: segments
 * between two followers are interpolated, and a first follower more than 0x51 (sqrt 0x1A44)
 * from the head moves a quarter of the way to it. */
void Centipede_UpdateSegmentPositions(struct ChaseActor *actor, s32 divisor, s32 threshold)
{
    struct TentacleBody *body = actor->base.context;
    struct ContactPosition delta;
    struct ContactPosition head;
    struct ContactPosition firstDelta;
    s32 i;
    s32 first;
    s32 run;
    u8 minimumDivisor;
    head = ((struct SceneActorAnimationSequenceDrawable *)actor->base.drawable)->sprite.position;
    for (i = 0; i < body->segmentCount; i++) {
        struct TentacleAnimationSegment *segment = &body->segments[i];
        if (Centipede_SegmentHasStatus(segment, TENTACLE_SEGMENT_FOLLOWS_TRAIL)
            && !Centipede_SegmentHasStatus(segment, TENTACLE_SEGMENT_REMOVED)) {
            Centipede_Difference(&delta, &segment->targetPosition,
                                 &body->segments[i].sprite.position);
            if (Centipede_LengthSquared(&delta) > threshold) {
                minimumDivisor = 1;
                if (divisor < minimumDivisor)
                    divisor = 1;
                body->segments[i].sprite.position.x += Div(delta.x, divisor);
                body->segments[i].sprite.position.y += Div(delta.y, divisor);
                body->segments[i].sprite.position.z += Div(delta.z, divisor);
            }
        }
    }

    Centipede_TargetMarkedSegment(actor);
    head = ((struct SceneActorAnimationSequenceDrawable *)actor->base.drawable)->sprite.position;
    first = 255;
    run = 0;
    for (i = 0; i < body->segmentCount; i++) {
        struct TentacleAnimationSegment *segment = &body->segments[i];
        if (!Centipede_SegmentHasStatus(segment, TENTACLE_SEGMENT_REMOVED)) {
            if (Centipede_SegmentHasStatus(segment, TENTACLE_SEGMENT_FOLLOWS_TRAIL)) {
                if (first != 255)
                    Centipede_InterpolateSegmentPositions(actor, &head,
                                                          &body->segments[i].sprite.position,
                                                          first, first + run);
                else {
                    Centipede_Difference(&firstDelta, &head, &body->segments[i].sprite.position);
                    if (Centipede_LengthSquared(&firstDelta) > 0x1A44) {
                        body->segments[i].sprite.position.x += Div(firstDelta.x, 4);
                        body->segments[i].sprite.position.y += Div(firstDelta.y, 4);
                        body->segments[i].sprite.position.z += Div(firstDelta.z, 4);
                    }
                }
                head = body->segments[i].sprite.position;
                first = 255;
                run = 0;
            } else {
                if (first == 255)
                    first = i;
                run++;
            }
        }
    }

    Centipede_UpdateSegmentHeadings(&actor->base);
}
