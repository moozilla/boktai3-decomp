#include "scene/motion/scene_actor_chase_shared.h"
#include "engine/word_flags.h"
#include "scene/actor/scene_actor_control_helpers.h"
#include "monsters/bat.h"
void SceneActorControl_ResetCollisionPhase(struct ChaseActor *actor)
{
    struct Bat *bat = actor->base.context;
    WordFlags_Set(0x100000, &actor->base.statusFlags);
    SceneActorChase_ClearWordFlags(&bat->flags,
                                   BAT_FLAG_GROUNDED | BAT_FLAG_ROOSTING | BAT_FLAG_RECOILING);
    {
        struct ContactCollider *collider = &actor->base.colliderB;
        u32 mask;
        mask = ~CONTACT_COLLIDER_DISABLED;
        mask &= collider->flags;
        collider->flags = mask;
    }
}
