#include "global.h"
#include "scene/actor/scene_actor_placement.h"

void SceneActorControl_RestoreInactiveDefaults(struct ChaseActor *actor)
{
    u32 flags, active;
    if (!SceneActorPlacement_IsUnavailable((struct RoomActor *)actor)) {
        active = 1;
        flags = actor->base.behaviorFlags;
        active &= flags;
        if (!active && (flags & 2)) {
            SceneActorRegistry_RestoreActorDefaults(actor);
            actor->base.colliderA.responseValue = 0;
        }
    }
}
