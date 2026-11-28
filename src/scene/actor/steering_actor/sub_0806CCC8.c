#include "scene/motion/scene_steering_actor.h"
static inline u8 Used(const u32 *mask, u32 bit)
{
    if (*mask & bit)
        return 1;
    return 0;
}
// confidence=low: gives every waiting (state 3) steering actor a target, lifetime and vertical
// velocity and moves it to state 4.
void sub_0806CCC8(struct ContactPosition *target, s32 lifetime, s32 speed)
{
    struct SceneSteeringActorPool *pool = gSceneSteeringActorPool;
    struct SceneSteeringActor *slots = pool->slots;
    s32 i;
    if (pool) {
        for (i = 0; i < 8; i++) {
            struct SceneSteeringActor *slot = &slots[i];
            if (Used(&pool->used, 1 << i) && slot->state == 3) {
                slot->lifetime = lifetime;
                slot->velocity.y = speed;
                slot->target = *target;
                slot->state = 4;
                slot->enter = 1;
            }
        }
    }
}
