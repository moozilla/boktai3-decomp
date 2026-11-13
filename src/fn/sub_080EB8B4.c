#include "octopus.h"

void Octopus_ClearStateChangedFlag(struct SceneActorRegistryResetView *actor)
{
    if (actor->field2B1 != 0)
        actor->field2B1 = 0;
}
