#include "scene/motion/scene_actor_terrain_reaction.h"
#include "scene/actor/scene_actor_control_helpers.h"
#include "scene/motion/scene_actor_chase.h"
#include "scene/motion/scene_actor_chase_shared.h"
#include "engine/word_flags.h"

void SceneActorControl_SetCollisionResponse(struct ChaseActor *actor)
{
    {
        struct SceneActorChaseTracking *tracking = &actor->base.tracking;
        u32 flags = 8;
        flags |= tracking->flags;
        tracking->flags = flags;
    }
    if (!SceneActorChase_QueryMotionFlags(actor, 0x100)) {
        struct SceneActorControlMotionState *state = SceneActorControl_GetMotionState(actor);
        if (WordFlags_Has(2, &state->flags3D4)) {
            SceneActorChase_SetMotionFlags(actor, 0x100);
            Chase_SetBehavior(actor, 3);
        }
    }
}
