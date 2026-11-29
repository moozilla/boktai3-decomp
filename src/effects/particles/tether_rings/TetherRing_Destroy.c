#include "effects/particles/proximity_emitter.h"
u32 TetherRing_Destroy(struct ProximityEmitter *emitter)
{
    s32 i;

    Sprite_Remove(&emitter->primary.sprite);
    Sprite_Remove(&emitter->secondary.sprite);
    for (i = 0; i < 8; i++)
        Effect_Remove(&emitter->particles[i]);
    return 0;
}
