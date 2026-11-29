#include "effects/particles/particle_group.h"
#include "engine/ram.h"
#include "engine/task_manager.h"
void Effect_Remove(void *);
u32 ImpactParticleManager_Kill(struct ParticleGroupManager *manager)
{
    s32 i, j;

    for (i = 0; i < 6; i++) {
        struct ParticleGroup *group = &manager->groups[i];

        if (group->active) {
            for (j = 0; j < 8; j++) {
                struct ParticleGroupParticle *particle = &group->particles[j];
                u32 *sprite = &particle->flags;

                if (particle->active)
                    Effect_Remove(sprite);
            }
        }
    }
    Task_SetManager(NULL, &gParticleGroupManager);
    return 0;
}
