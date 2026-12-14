#include "monsters/centipede/centipede_body.h"
#include "global.h"

static inline u8 TestMask(u8 flags, u32 mask)
{
    if (flags & mask)
        return TRUE;
    return FALSE;
}

void Centipede_HideRemovedSegments(struct TentacleBody *body)
{
    s32 i = 0;
    if (i < body->segmentCount) {
        u32 mask = 1;
        s16 *savedCountPtr = &body->segmentCount;
        struct TentacleAnimationSegment *segment = body->segments;
        u8 *flagsPtr = &segment->animation.status;
        u32 *fieldPtr = &segment->sprite.flags;
        do {
            if (TestMask(*flagsPtr, mask))
                *fieldPtr = mask;
            flagsPtr += sizeof(*segment);
            fieldPtr = (u32 *)((u8 *)fieldPtr + sizeof(*segment));
            i++;
        } while (i < *savedCountPtr);
    }
}
