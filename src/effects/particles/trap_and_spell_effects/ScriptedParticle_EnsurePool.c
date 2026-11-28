#include "global.h"
#include "engine/ram.h"
#include "effects/particles/scripted_particle.h"

struct ScriptedParticlePool *ScriptedParticle_EnsurePool(void)
{
    struct ScriptedParticlePool *pool;

    if (gScriptedParticlePool)
        return (struct ScriptedParticlePool *)gScriptedParticlePool;
    pool = Task_Create(10, sizeof(*pool));
    if (pool) {
        Task_SetCallbacks(pool, (void (*)(void *))ScriptedParticle_UpdatePool,
                          (void (*)(void *))ScriptedParticle_DestroyPool);
        if (ScriptedParticle_InitPool(pool) < 0) {
            Task_Kill(pool);
            return NULL;
        }
    }
    return pool;
}
