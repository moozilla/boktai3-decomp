#include "scene/motion/scene_actor_terrain_reaction.h"
#include "scene/actor/scene_actor_control_helpers.h"
#include "scene/motion/scene_actor_chase.h"
#include "scene/motion/scene_actor_chase_shared.h"
#include "engine/word_flags.h"
#include "monsters/bat.h"

void SceneActorControl_SetCollisionResponse(struct ChaseActor *actor)
{
    u32 mask;
    struct SceneActorChaseTracking *tracking = &actor->base.tracking;
    u32 flags = 8;
    flags |= tracking->flags;
    tracking->flags = flags;
    mask = 0x100;
    if (!(actor->base.motionFlags & mask)) {
        struct Bat *bat = actor->base.context;
        if (WordFlags_Has(BAT_FLAG_ROOSTING, &bat->flags)) {
            u32 mask = 0x100;
            actor->base.motionFlags |= mask;
            Chase_SetBehavior(actor, 3);
        }
    }
}
