#include "monsters/centipede/centipede_body.h"
#include "scene/collision/scene_body_api.h"
void TerrainOverlay_QueueAddActor(void *);
inline static u8 TestMask(u8 *flags, char mask)
{
    if ((*flags) & mask)
        return 1;
    return 0;
}

void Centipede_ActivateMarkedSegment(struct RoomActor *actor)
{
    struct TentacleBody *context = actor->context;
    s32 found = 0xff;
    s32 i;
    for (i = 0; i < context->segmentCount; i++) {
        if (TestMask(&context->segments[i].animation.status, 4)) {
            found = i;
            break;
        }
    }

    if (found != 0xff) {
        u16 marked;
        SceneBody_Init(&context->markedSegmentBody, actor->body.id + 1,
                       &context->segments[found].sprite.position, 0, 7, context);
        context->markedSegmentBody.sprite = &context->segments[found];
        TerrainOverlay_QueueAddActor(&context->markedSegmentBody);
        marked = 1;
        context->attackFlags |= marked;
    }
}
