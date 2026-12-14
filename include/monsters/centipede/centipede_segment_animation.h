#ifndef GUARD_MONSTERS_CENTIPEDE_CENTIPEDE_SEGMENT_ANIMATION_H
#define GUARD_MONSTERS_CENTIPEDE_CENTIPEDE_SEGMENT_ANIMATION_H

#include "engine/video/display_sequence.h"
#include "engine/video/sprite.h"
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

/* One body segment of the Tentacle (the centipede): its own sprite and graphics, laid out as
 * a monster's drawable begins (struct SceneActorAnimationSequenceDrawable), an attack and a
 * body collider, and its animation. sprite.position is the segment's position. */
struct TentacleAnimationSegment {
    struct DisplaySequenceSprite sprite;
    struct SpriteRenderResource graphics; /* AnimData_Load fills it */
    struct ContactCollider attackCollider, bodyCollider;
    struct TentacleSegmentAnimation animation;
    u8 impulseHeading;
    u8 wavePhase;  /* sine index of the sideways wave (Centipede_UpdateSegmentWave) */
    u8 startPhase; /* written i * 0x18 at creation (CentipedeBody_InitSegmentAnimations); no reader found */
    u8 unknown10B[9];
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

#endif
