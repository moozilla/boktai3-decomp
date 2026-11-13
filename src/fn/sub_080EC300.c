#include "octopus.h"

u32 Octopus_GetAnimationStatus(struct SceneActorRegistryResetView *actor)
{
    struct DisplaySequenceState *sequence = &((struct OctopusSpriteDrawable *)actor->drawable)->sequence;
    if (sequence->index == 3)
        return 1;
    if (sequence->index == 4)
        return 0;
    return sequence->index;
}
