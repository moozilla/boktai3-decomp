#include "scene/actor/scene_actor_control_helpers.h"
/* Clears motion flag 0x100 and tracking flag 8 (pursuing; see Bat_OnAttackHit). No caller found. */
void Bat_ClearPursuit(struct ChaseActor *actor)
{
    struct SceneActorChaseTracking *tracking;
    {
        u16 *flags = &actor->base.motionFlags;
        u32 mask = ~0x100;
        mask &= *flags;
        *flags = mask;
    }
    tracking = &actor->base.tracking;
    {
        u32 mask = ~8;
        mask &= tracking->flags;
        tracking->flags = mask;
    }
}
