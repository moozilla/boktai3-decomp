#include "octopus.h"

void Octopus_ClearAnimationRestartFlag(struct SceneActorRegistryResetView *actor)
{
    if (actor->field2B1 != 0)
        actor->field2B1 = 0;
}
