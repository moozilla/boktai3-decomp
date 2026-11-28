#include "effects/particles/particle_group.h"
#include "engine/ram.h"
void Effect_Remove(void *);

void ImpactParticleManager_ClearActiveGroups(void)
{
    struct ParticleGroupManager *manager = gParticleGroupManager;
    s32 i, j;

    if (!manager)
        return;
    for (i = 0; i < 6; i++) {
        struct ParticleGroup *group = &manager->groups[i];

        if (group->active) {
            for (j = 0; j < 8; j++) {
                struct ParticleGroupParticle *particle = &group->particles[j];
                u32 *sprite = &particle->flags;

                if (particle->active) {
                    Effect_Remove(sprite);
                    particle->active = 0;
                }
            }
            group->active = 0;
        }
    }
}
