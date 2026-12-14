#include "monsters/centipede/centipede_body.h"
#include "engine/video/sprite.h"
#include "scene/motion/scene_actor_availability.h"

s32 Mod(s32, s32);

inline static u8 TestMask(struct TentacleAnimationSegment *e, char mask)
{
    if (e->animation.status & mask)
        return 1;
    return 0;
}

void Centipede_ShiftSegmentTrail(struct ChaseActor *actor)
{
    struct TentacleBody *body;
    struct ContactPosition carry;
    struct DisplaySequenceSprite *sprite;
    s32 i;
    if (SceneActor_ActionsBlocked(actor))
        return;
    body = actor->base.context;
    if (Mod(actor->base.frameCounter, body->trailShiftPeriod))
        return;
    sprite = actor->base.drawable;
    carry = sprite->position;
    for (i = 0; i < body->segmentCount; i++) {
        if (TestMask(&body->segments[i], TENTACLE_SEGMENT_FOLLOWS_TRAIL) && !TestMask(&body->segments[i], TENTACLE_SEGMENT_REMOVED)) {
            struct ContactPosition previous = body->segments[i].sprite.position;
            body->segments[i].targetPosition = carry;
            carry = previous;
        }
    }
}
