#include "effects/particles/spark_particle.h"
s32 SparkParticle_InitPool(struct SparkParticlePool *pool)
{
    s32 i;
    pool->sequenceResource = ScriptProc_Start(0x922E, 0xD1B8);
    if (!pool->sequenceResource)
        return -1;
    pool->graphics = AnimData_FindEntry(0x1C1A);
    if (!pool->graphics)
        return -1;
    for (i = 0; i < 48; i++) {
        struct SparkParticle *particle = &pool->particles[i];
        struct SparkParticleSprite *sprite = &particle->sprite;

        particle->active = 0;
        ParticleSprite_Initialize(sprite, pool->graphics, 0);
        Effect_SetOrigin(sprite, -8, -10);
        sprite->renderMode = 2;
        sprite->flags |= 1;
    }
    gSparkParticlePool = pool;
    return 0;
}
