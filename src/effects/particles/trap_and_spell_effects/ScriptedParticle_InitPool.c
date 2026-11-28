#include "global.h"
#include "engine/ram.h"
#include "effects/particles/scripted_particle.h"

s32 ScriptedParticle_InitPool(struct ScriptedParticlePool *pool)
{
    s32 i;

    gScriptedParticlePool = (u8 *)pool;
    for (i = 0; i < 48; i++)
        pool->particles[i].index = -1;
    return 0;
}
