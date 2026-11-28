#include "global.h"
#include "engine/engine.h"
#include "objects/sun_orb/sun_orb_effect.h"

void OrbitEffect_RemoveTrailSprites(struct OrbitEffect *effect)
{
    s32 i;

    for (i = 0; i < 12; i++)
        Effect_Remove(&effect->trails[i]);
}
