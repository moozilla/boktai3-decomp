#include "global.h"
#include "effects/particles/particle_group.h"
#include "engine/ram.h"

s32 ImpactParticleManager_Initialize(struct ParticleGroupManager *, s32);
s32 ImpactParticleManager_Update(struct ParticleGroupManager *);
u32 ImpactParticleManager_Kill(struct ParticleGroupManager *);

struct ParticleGroupManager *ImpactParticleManager_Create(s32 context)
{
    struct ParticleGroupManager *manager;

    if (gParticleGroupManager)
        return (struct ParticleGroupManager *)gParticleGroupManager;
    manager = Task_Create(10, sizeof(*manager));
    if (manager) {
        Task_SetCallbacks(manager, (void (*)(void *))ImpactParticleManager_Update,
                          (void (*)(void *))ImpactParticleManager_Kill);
        if (ImpactParticleManager_Initialize(manager, context) < 0) {
            Task_Kill(manager);
            return NULL;
        }
    }
    return manager;
}
