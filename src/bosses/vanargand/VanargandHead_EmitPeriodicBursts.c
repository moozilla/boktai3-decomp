#include "bosses/vanargand/departure_burst.h"
// Spawns anchor bursts 0 and 1 at phases 0 and 13 of a 16-tick cycle; sibling of VanargandHead_EmitPeriodicParticles

void VanargandHead_EmitPeriodicBursts(struct DepartureActor *p, s32 timer)
{
    if (!(timer & 15))
        ActorEffect_SpawnBurstAtAnchor(p, 0);
    if (!((timer + 3) & 15))
        ActorEffect_SpawnBurstAtAnchor(p, 1);
}
