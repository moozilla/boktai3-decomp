#include "global.h"
#include "effects/particles/animated_particle.h"
#include "engine/task.h"
s32 ImpactBurstManager_Initialize(struct AnimatedParticleManager *, s32);
s32 ImpactBurstManager_Update(struct AnimatedParticleManager *);
u32 ImpactBurstManager_Destroy(struct AnimatedParticleManager *);

struct AnimatedParticleManager *ImpactBurstManager_Create(s32 context)
{
    struct AnimatedParticleManager *manager = Task_Create(9, sizeof(*manager));

    if (manager) {
        Task_SetCallbacks(manager, (void (*)(void *))ImpactBurstManager_Update,
                          (void (*)(void *))ImpactBurstManager_Destroy);
        if (ImpactBurstManager_Initialize(manager, context) < 0) {
            Task_Kill(manager);
            return NULL;
        }
    }
    return manager;
}
