#include "scene/motion/scene_steering_actor.h"
static inline u8 IsSlotUsed(u32 *used, s32 i)
{
    if (*used & (1 << i))
        return TRUE;
    return FALSE;
}

struct SceneSteeringActor *SceneSteeringActor_Allocate(struct SceneSteeringActorPool *pool)
{
    s32 i;
    struct SceneSteeringActor *slot;
    for (i = 0; i < 8; i++) {
        if (!IsSlotUsed(&pool->used, i)) {
            slot = &pool->slots[i];
            pool->used |= 1 << i;
            slot->index = i;
            return slot;
        }
    }
    return 0;
}
