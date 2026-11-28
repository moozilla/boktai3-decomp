#include "bosses/vanargand/timed_sprite.h"
#include "engine/video/sprite.h"
#include "engine/task.h"

void VanargandHead_InitImpactSprite(struct DisplaySequenceSprite *, struct SpriteRenderResource *,
                                    struct ContactPosition *, s32);
u32 TimedSprite_Init(struct TimedSprite *p, struct ContactPosition *pos, s32 frame, s32 sinkSpeed)
{
    VanargandHead_InitImpactSprite(&p->sprite, &p->resource, pos, frame);
    p->age = 0;
    p->sinkSpeed = sinkSpeed;
    return 0;
}
