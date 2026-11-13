#include "octopus.h"

s32 Octopus_UpdateBodyColliderPosition(struct SceneActorRegistryResetView *actor)
{
    Collider_SetPosition(&actor->colliderA, &actor->body.position, 0);
    return 1;
}
