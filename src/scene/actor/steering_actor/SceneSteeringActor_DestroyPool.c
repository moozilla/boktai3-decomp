#include "scene/motion/scene_steering_actor.h"
void ScaledShadow_Destroy(void *);
static inline u8 Used(struct SceneSteeringActorPool *pool, u32 bit)
{
    if (pool->used & bit)
        return 1;
    return 0;
}
s32 SceneSteeringActor_DestroyPool(struct SceneSteeringActorPool *pool)
{
    s32 i;
    for (i = 0; i < 8; i++) {
        if (Used(pool, 1U << i)) {
            if (!pool->slots[i].shadowStatus) {
                ScaledShadow_Destroy(pool->slots[i].shadow);
                pool->slots[i].shadowStatus = 255;
            }
            Sprite_Remove(&pool->slots[i]);
        }
    }
    gSceneSteeringActorPool = NULL;
    return 0;
}
