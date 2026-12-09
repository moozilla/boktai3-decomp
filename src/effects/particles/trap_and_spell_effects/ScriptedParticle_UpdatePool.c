#include "global.h"
#include "engine/ram.h"
#include "effects/particles/scripted_particle.h"

extern const u32 gScriptedParticleStateHandlers[];

u32 ScriptedParticle_UpdatePool(struct ScriptedParticlePool *pool)
{
    s32 i;

    for (i = 0; i < 48; i++) {
        if (pool->particles[i].index >= 0)
            Callback_InvokeActor(&pool->particles[i], gScriptedParticleStateHandlers[pool->particles[i].state]);
    }
    return 0;
}
