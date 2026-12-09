#include "global.h"
#include "engine/ram.h"
#include "effects/particles/scripted_particle.h"

void SceneMovingParticle_NoopHook(void);
void DriftingSprite_Update(struct ScriptedParticle *s);
static void *sScriptedParticleStateHandlers[] = {
    SceneMovingParticle_NoopHook,
    DriftingSprite_Update,
    ScriptedParticle_ReleaseSlot,
};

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
