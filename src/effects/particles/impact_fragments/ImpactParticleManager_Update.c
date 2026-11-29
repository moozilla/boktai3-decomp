#include "global.h"
#include "effects/particles/particle_group.h"
#include "engine/video/render.h"

void ImpactParticleGroup_UpdateFrozen(struct ParticleGroupManager *, struct ParticleGroup *);
void ImpactParticleGroup_UpdateBouncing(struct ParticleGroupManager *, struct ParticleGroup *);
void ImpactParticleGroup_Update(struct ParticleGroupManager *, struct ParticleGroup *);
s32 ImpactParticleManager_Update(struct ParticleGroupManager *manager)
{
    s32 i;

    if (gEnginePauseFlags) {
        for (i = 0; i < 6; i++) {
            if (manager->groups[i].active)
                ImpactParticleGroup_UpdateFrozen(manager, &manager->groups[i]);
        }
    } else {
        for (i = 0; i < 6; i++) {
            if (manager->groups[i].active) {
                if (manager->groups[i].type <= 8)
                    ImpactParticleGroup_UpdateBouncing(manager, &manager->groups[i]);
                else
                    ImpactParticleGroup_Update(manager, &manager->groups[i]);
            }
        }
    }
    manager->timer++;
    return 0;
}
