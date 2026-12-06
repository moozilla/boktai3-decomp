#include "global.h"
#include "engine/video/anim_sprite.h"
// Sums the frame durations of one keyframe sequence in an AnimSpriteResource

s32 Anim_GetSequenceDuration(u32 unused, struct AnimSpriteResource *resource, s32 sequence)
{
    struct AnimationKeyframeSequence *table = resource->sequences;
    struct AnimationKeyframeSequence *entry =
        (struct AnimationKeyframeSequence *)((sequence * 8) + (u32)table);
    struct AnimationKeyframe *frames =
        (struct AnimationKeyframe *)(resource->frameData + entry->offset);
    s32 i, sum;

    for (i = 0, sum = 0; i < entry->frameCount; i++)
        sum += frames[i].duration;
    return sum;
}
