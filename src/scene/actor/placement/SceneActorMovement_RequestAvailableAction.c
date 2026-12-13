#include "scene/motion/scene_actor_availability.h"
#include "scene/actor/scene_actor_state.h"
#include "scene/actor/scene_actor_registry.h"
void SceneActorBehavior_UpdateColliders(struct ChaseActor *);

s32 SceneActorMovement_RequestAvailableAction(struct ChaseActor *actor)
{
    u32 result;

    /* The unconditional first store requires a valid actor. */
    actor->base.spottedObjectId = 0;
    if (!SceneActor_ActionsBlocked(actor)) {
        SceneActorBehavior_UpdateColliders(actor);
        result = 1;
    } else {
        result = 0;
    }
    return result;
}
