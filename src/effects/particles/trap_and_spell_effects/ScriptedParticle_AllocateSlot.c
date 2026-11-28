#include "global.h"
#include "engine/ram.h"
#include "effects/particles/scripted_particle.h"

struct ScriptedParticle *ScriptedParticle_AllocateSlot(struct ScriptedParticlePool *pool)
{
    s32 i;

    for (i = 0; i < 48; i++) {
        struct ScriptedParticle *particle = &pool->particles[i];

        if (particle->index < 0) {
            particle->index = i;
            return particle;
        }
    }
    return NULL;
}
