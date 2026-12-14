#include "monsters/chase_actor.h"
#include "global.h"
#include "monsters/centipede/centipede_body.h"
extern s16 gSineTable[];
static inline u8 isActive(struct TentacleAnimationSegment *segment)
{
    u32 value = segment->animation.status;
    if (TENTACLE_SEGMENT_FOLLOWS_TRAIL & value)
        return 1;
    return 0;
}
static inline u8 isHidden(struct TentacleAnimationSegment *segment)
{
    u32 value = segment->animation.status;
    if (TENTACLE_SEGMENT_REMOVED & value)
        return 1;
    return 0;
}
static inline s32 fixedMultiply(s32 a, s32 b)
{
    s32 product = a * b;
    if (product >= 0)
        return product >> 12;
    return -((-product) >> 12);
}
void ActorTrail_ApplyAngularOffsets(struct ChaseActor *actor, s32 magnitude, s32 angleStep,
                                    s32 mode)
{
    struct TentacleBody *trail = actor->base.context;
    s32 i;
    for (i = 0; i < trail->segmentCount; i++) {
        if (isActive(&trail->segments[i]) && !isHidden(&trail->segments[i])) {
            if (mode == 0) {
                trail->segments[i].offset.y +=
                    fixedMultiply(gSineTable[trail->segments[i].swayAngle], magnitude);
            } else {
                trail->segments[i].offset.x += fixedMultiply(
                    gSineTable[(trail->segments[i].swayAngle + 0x40) & 0xFF], magnitude);
                trail->segments[i].offset.z +=
                    fixedMultiply(gSineTable[trail->segments[i].swayAngle], magnitude);
            }
            trail->segments[i].swayAngle += angleStep;
        }
    }
}
