#include "monsters/centipede/centipede_body.h"

static inline void VecSub(struct ContactPosition *d, struct ContactPosition *a,
                          struct ContactPosition *b)
{
    d->x = a->x - b->x;
    d->y = a->y - b->y;
    d->z = a->z - b->z;
}

void Centipede_UpdateSegmentHeadings(struct RoomActor *actor)
{
    struct TentacleBody *context = actor->context;
    struct ContactPosition d;
    struct ContactPosition prev = actor->body.position;
    s32 i;
    for (i = 0; i < context->segmentCount; i++) {
        if (!TentacleSegment_HasStatus(&context->segments[i].animation, TENTACLE_SEGMENT_REMOVED)) {
            VecSub(&d, &prev, &context->segments[i].sprite.position);
            context->segments[i].animation.direction = Math_Atan2(d.x, d.z);
            prev = context->segments[i].sprite.position;
        }
    }
}
