#include "global.h"
#include "engine/ram.h"
#include "effects/particles/scripted_particle.h"

u32 ScriptedParticle_DestroyPool(struct ScriptedParticlePool *pool)
{
    s32 i;

    for (i = 0; i < 48; i++) {
        struct ScriptedParticle *particle = &pool->particles[i];

        if (particle->index >= 0)
            Sprite_Remove(&particle->sprite);
    }
    gScriptedParticlePool = NULL;
    return 0;
}
