#include "monsters/chase_actor.h"
#include "monsters/centipede/centipede_body.h"
#include "scene/motion/scene_actor_chase_shared.h"
inline static u8 TestMask(struct TentacleAnimationSegment *e, char mask)
{
    if (e->animation.status & mask)
        return 1;
    return 0;
}

void Centipede_TargetMarkedSegment(struct ChaseActor *actor)
{
    struct TentacleBody *context = actor->base.context;
    s32 found = 0xff;
    s32 i;
    for (i = 0; i < context->segmentCount; i++) {
        if (TestMask(&context->segments[i], 4)) {
            found = i;
            break;
        }
    }
    if (found != 0xff) {
        u32 mask = 1;
        if (SceneActorChase_TestField(&context->attackFlags, mask)) {
            context->markedSegmentBody.position = context->segments[found].sprite.position;
            context->markedSegmentBody.sprite = &context->segments[found];
        }
    }
}
