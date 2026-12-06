#include "bosses/vanargand/sprite_particles.h"

void *Task_Create(u32, u32);
void Task_SetCallbacks(void *, void *, void *);
s32 VanargandParticle_InitManager(struct VanargandParticlePool *);
s32 VanargandParticle_UpdateManager(struct VanargandParticlePool *);
u32 VanargandParticle_DestroyManager(struct VanargandParticlePool *);

struct VanargandParticlePool *VanargandParticle_CreateManager(void)
{
    struct VanargandParticlePool *pool = Task_Create(8, sizeof(struct VanargandParticlePool));
    if (pool) {
        Task_SetCallbacks(pool, VanargandParticle_UpdateManager, VanargandParticle_DestroyManager);
        if (VanargandParticle_InitManager(pool) < 0) {
            Task_Kill(pool);
            return 0;
        }
    }
    return pool;
}
