#include "global.h"
#include "engine/ram.h"
#include "effects/particles/scripted_particle.h"

static u32 sScriptedParticleStateHandlers[] = {0x8126141, 0x8126171, 0x812632D};

u32 ScriptedParticle_UpdatePool(struct ScriptedParticlePool *pool)
{
    s32 i;

    for (i = 0; i < 48; i++) {
        if (pool->particles[i].index >= 0)
            Callback_InvokeActor(&pool->particles[i],
                                 sScriptedParticleStateHandlers[pool->particles[i].state]);
    }
    return 0;
}
