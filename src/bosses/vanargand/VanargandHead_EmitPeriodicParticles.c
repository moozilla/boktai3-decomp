#include "bosses/vanargand/departure_burst.h"
void VanargandHead_EmitPeriodicParticles(void *actor, s32 frame)
{
    if ((frame & 0xf) == 0)
        ActorEffect_SpawnRandomizedBurst(actor, 0);
    if (((frame + 3) & 0xf) == 0)
        ActorEffect_SpawnRandomizedBurst(actor, 1);
}
