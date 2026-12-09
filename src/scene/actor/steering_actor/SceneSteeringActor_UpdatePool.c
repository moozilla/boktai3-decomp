#include "scene/motion/scene_steering_actor.h"
typedef void (*SteeringStateCallback)(struct SceneSteeringActorPool *, struct SceneSteeringActor *);
void SceneSteeringActor_NoOp(void);
void SceneSteeringActor_Appear(struct SceneSteeringActorPool *, struct SceneSteeringActor *);
void SceneSteeringActor_AppearIdle(struct SceneSteeringActorPool *, struct SceneSteeringActor *);
void SceneSteeringActor_BobInPlace(struct SceneSteeringActorPool *, struct SceneSteeringActor *);
void SceneSteeringActor_FlyTowardTarget(void *, struct SceneSteeringActor *);
void SceneSteeringActor_DestroySlot(struct SceneSteeringActorPool *, struct SceneSteeringActor *);
static void (*sSceneSteeringActorStateHandlers[])() = {
    SceneSteeringActor_NoOp,
    SceneSteeringActor_Appear,
    SceneSteeringActor_AppearIdle,
    SceneSteeringActor_BobInPlace,
    SceneSteeringActor_FlyTowardTarget,
    SceneSteeringActor_DestroySlot,
};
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
            if (Used(pool, 1U << i))
                sSceneSteeringActorStateHandlers[slots[i].state](pool, &slots[i]);
        }
    }
    return 0;
}
