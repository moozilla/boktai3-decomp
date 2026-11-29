#include "global.h"
#include "effects/particles/particle_group.h"
#include "engine/engine.h"
#include "engine/ram.h"

void Effect_Initialize(void *, void *, int);
void Effect_SetOrigin(void *, int, int);
s32 ImpactParticleManager_Initialize(struct ParticleGroupManager *manager)
{
    s32 i, j;

    gParticleGroupManager = manager;
    manager->small = AnimData_FindEntry(0x1c1c);
    manager->large = AnimData_FindEntry(0x1c1e);
    for (i = 0; i < 6; i++) {
        manager->groups[i].active = 0;
        for (j = 0; j < 8; j++) {
            u32 *sprite = &manager->groups[i].particles[j].flags;

            Effect_Initialize(sprite, manager->small, 1);
            Effect_SetOrigin(sprite, -4, -4);
        }
    }
    manager->timer = 0;
    return 0;
}
