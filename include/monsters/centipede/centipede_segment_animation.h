#ifndef GUARD_MONSTERS_CENTIPEDE_CENTIPEDE_SEGMENT_ANIMATION_H
#define GUARD_MONSTERS_CENTIPEDE_CENTIPEDE_SEGMENT_ANIMATION_H

#include "engine/video/display_sequence.h"
#include "scene/collision/contact_collider.h"

enum TentacleSegmentStatus {
    TENTACLE_SEGMENT_REMOVED = 1, /* body collider removed */
    TENTACLE_SEGMENT_FOLLOWS_TRAIL = 2, /* position advances with the body */
    TENTACLE_SEGMENT_MARKED = 4, /* referenced by the separate segment actor */
};

struct TentacleSegmentAnimation {
    struct DisplaySequenceState sequence;
    void *script;
    u8 direction, status;
};

struct TentacleAnimationSegment {
    u32 flags;
    u8 unknown4[0xC];
    u16 frame;
    u8 unknown12[0x1C - 0x12];
    struct ContactPosition position;
    u8 unknown24[0x48 - 0x24];
    struct ContactCollider attackCollider, bodyCollider;
    struct TentacleSegmentAnimation animation;
    u8 impulseHeading;
    u8 unknown109[0xB];
    struct ContactPosition targetPosition;
    struct ContactPosition offset;
    void *owner; /* the centipede that owns the segment */
};

typedef char
    TentacleAnimationSegmentSize[(sizeof(struct TentacleAnimationSegment) == 0x128) ? 1 : -1];

static inline u8 TentacleSegment_HasStatus(struct TentacleSegmentAnimation *animation, u8 mask)
{
    if (mask & animation->status)
        return 1;
    return 0;
}

struct TentacleBodyAnimationView {
    u8 unknown0[0x2C2];
    u16 speed;
    u32 profileMode;
    u8 unknown2C8[0x308 - 0x2C8];
    u32 profileId;
    u8 unknown30C[0x3D4 - 0x30C];
    struct TentacleAnimationSegment segments[4];
    u8 unknown874;
    u8 spin;
    u8 unknown876[0x8DA - 0x876];
    s16 segmentCount;
    u8 unknown8DC[0x8E6 - 0x8DC];
    u16 releaseFrame; /* Spread release begins after this frame. */
};

static inline void *TentacleSegment_ScriptAt(struct TentacleBodyAnimationView *body, s32 offset)
{
    void **script = &body->segments[0].animation.script;
    return *(void **)((u8 *)script + offset);
}

#endif
