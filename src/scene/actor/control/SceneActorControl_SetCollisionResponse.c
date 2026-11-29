#include "scene/motion/scene_actor_terrain_reaction.h"
#include "scene/actor/scene_actor_control_helpers.h"
#include "scene/motion/scene_actor_chase.h"
#include "scene/motion/scene_actor_chase_shared.h"
#include "engine/word_flags.h"

void SceneActorControl_SetCollisionResponse(struct ChaseActor *actor)
{
    u32 mask;
    {
        struct SceneActorChaseTracking *tracking = &actor->base.tracking;
        u32 flags = 8;
        flags |= tracking->flags;
        tracking->flags = flags;
    }
    mask = 0x100;
    if (!(actor->base.motionFlags & mask)) {
        struct SceneActorControlMotionState *state = SceneActorControl_GetMotionState(actor);
        if (WordFlags_Has(2, &state->flags3D4)) {
            {
                u32 mask = 0x100;
                actor->base.motionFlags |= mask;
            }
            Chase_SetBehavior(actor, 3);
        }
    }
}
