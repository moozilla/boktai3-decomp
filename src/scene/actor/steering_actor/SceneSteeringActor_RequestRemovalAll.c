#include "scene/motion/scene_steering_actor.h"
static inline u8 Used(const u32 *mask, u32 bit)
{
    if (*mask & bit)
        return 1;
    return 0;
}
void SceneSteeringActor_RequestRemovalAll(void)
{
    struct SceneSteeringActorPool *pool = gSceneSteeringActorPool;
    struct SceneSteeringActor *slots = pool->slots;
    s32 i;
    if (pool) {
        for (i = 0; i < 8; i++) {
            struct SceneSteeringActor *slot = &slots[i];
            if (Used(&pool->used, 1 << i) && slot->state != 5) {
                slot->state = 5;
                slot->enter = 1;
            }
        }
    }
}
