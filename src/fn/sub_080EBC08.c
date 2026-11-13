#include "octopus.h"

extern const u8 gUnk_08606338[];

extern const u8 gUnk_08606320[];

extern const u8 gUnk_0860634C[];

void Octopus_InitControlPresets(struct SceneActorRegistryResetView *actor)
{
    actor->callbacks284 = (void **)gUnk_08606338;
    actor->behaviorCallbacks = (void **)gUnk_08606320;
    actor->callbacks294 = (void **)gUnk_0860634C;
}
