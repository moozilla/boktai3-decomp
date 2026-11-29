#include "scene/motion/scene_steering_actor.h"
#include "engine/word_flags.h"
void SceneSteeringActor_RequestRemovalAll(void)
{
    struct SceneSteeringActorPool *pool = gSceneSteeringActorPool;
    struct SceneSteeringActor *slots = pool->slots;
    s32 i;
    if (pool) {
        for (i = 0; i < 8; i++) {
            struct SceneSteeringActor *slot = &slots[i];
            if (WordFlags_Has(1 << i, &pool->used) && slot->state != STEERING_DEPART) {
                slot->state = STEERING_DEPART;
                slot->enter = 1;
            }
        }
    }
}
