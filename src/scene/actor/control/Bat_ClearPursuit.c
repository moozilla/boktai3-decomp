#include "scene/actor/scene_actor_control_helpers.h"
/* Bat_ClearPursuit: Clears actor flag 0x100 and status bit 8; retains the existing provisional file-local name. */
void Bat_ClearPursuit(struct ChaseActor *actor)
{
    struct SceneActorChaseTracking *tracking;
    {
        u16 *flags = &actor->base.motionFlags;
        u32 m = ~0x100;
        m &= *flags;
        *flags = m;
    }
    tracking = &actor->base.tracking;
    {
        u32 m = ~8;
        m &= tracking->flags;
        tracking->flags = m;
    }
}
