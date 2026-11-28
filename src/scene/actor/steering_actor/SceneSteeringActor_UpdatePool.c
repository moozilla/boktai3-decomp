#include "scene/motion/scene_steering_actor.h"
typedef void (*SteeringStateCallback)(struct SceneSteeringActorPool *, struct SceneSteeringActor *);
extern SteeringStateCallback gUnk_08605B98[];
static inline u8 Used(struct SceneSteeringActorPool *pool, u32 bit)
{
    if (pool->used & bit)
        return 1;
    return 0;
}
s32 SceneSteeringActor_UpdatePool(struct SceneSteeringActorPool *pool)
{
    struct SceneSteeringActor *slots = pool->slots;
    s32 i;
    if (pool->used) {
        for (i = 0; i < 8; i++) {
            struct SceneSteeringActor *slot = &slots[i];
            if (Used(pool, 1U << i))
                gUnk_08605B98[slot->state](pool, slot);
        }
    }
    return 0;
}
