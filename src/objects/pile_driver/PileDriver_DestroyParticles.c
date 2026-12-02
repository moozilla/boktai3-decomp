#include "objects/pile_driver/pile_driver_effects.h"
void PileDriver_DestroyParticles(struct PileDriver *panel)
{
    s32 i;
    for (i = 0; i < 32; i++)
        Effect_Remove(&panel->particles.entries[i]);
}
