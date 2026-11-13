#include "octopus.h"

void Octopus_InitProfileId(struct SceneActorRegistryResetView *actor)
{
    actor->profileId = SceneActorProfiles_FindOrAdd(actor->category, 0);
}
