#include "scene/motion/scene_steering_actor.h"
#include "engine/word_flags.h"
// Switches every used slot in STEERING_BOB to STEERING_FLY with the given target; lifetime and vertical speed (Sabata summon spin)
// confidence=low: gives every bobbing steering actor a target, lifetime and vertical
// velocity and sends it flying.
void SceneSteeringActor_LaunchBobbingTowardTarget(struct ContactPosition *target, s32 lifetime,
                                                  s32 speed)
{
    struct SceneSteeringActorPool *pool = gSceneSteeringActorPool;
    struct SceneSteeringActor *slots = pool->slots;
    s32 i;
    if (pool) {
        for (i = 0; i < 8; i++) {
            struct SceneSteeringActor *slot = &slots[i];
            if (WordFlags_Has(1 << i, &pool->used) && slot->state == STEERING_BOB) {
                slot->lifetime = lifetime;
                slot->velocity.y = speed;
                slot->target = *target;
                slot->state = STEERING_FLY;
                slot->enter = 1;
            }
        }
    }
}
