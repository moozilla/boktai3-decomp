#include "monsters/centipede/centipede_body.h"

void Sprite_BlinkUntilExpired(void *, void *, u32, u32);

void CentipedeBody_UpdateSegmentMotion(struct RoomActor *actor, void *arg)
{
    struct TentacleBody *context = actor->context;
    struct TentacleAnimationSegment *segments = context->segments;
    s32 i;
    for (i = 0; i < context->segmentCount; i++) {
        if (!CentipedeSpread_Test(&segments[i], TENTACLE_SEGMENT_REMOVED))
            Sprite_BlinkUntilExpired(&segments[i], arg, 10, 30);
    }
}
