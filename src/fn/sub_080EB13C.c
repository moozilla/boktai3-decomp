#include "octopus.h"

s32 Octopus_SetAnimationRefreshFlag(struct SceneActorRegistryResetView *actor)
{
    struct ContactCollider *t = &actor->colliderB;
    u32 m = 4;
    t->flags = m | t->flags;
    return 1;
}
