#include "global.h"
#include "engine/engine.h"
#include "engine/ram.h"
#include "engine/math/monster_particle_random.h"
#include "player/effects/player_particle_cloud.h"

// confidence=low: scatters particle anchors horizontally and raises them by sixteen units.
s32 PlayerParticleCloud_ScatterAnchors(void)
{
    struct CloudTask *p = gCloudTask;
    struct CloudParticle *particle;
    const u16 *table;
    union ParticleRandomTableSource source;
    s32 i;

    if (!p)
        return -1;

    particle = p->particles;
    source.halves[0] = (u16)RANDOM_TABLE_ADDR;
    source.halves[1] = RANDOM_TABLE_ADDR >> 16;
    table = ParticleRandom_GetTable(&source);

    for (i = 0; i < 40; i++, particle++) {
        s32 x, z;
        s32 minX, minZ;
        s32 sample;

        sample = ParticleRandom_ReadDirectSample(table);
        x = (u16)particle->origin.x;
        minX = x - 512;
        x = minX + (sample & 1023);
        particle->origin.x = x;

        sample = ParticleRandom_ReadDirectSample(table);
        z = (u16)particle->origin.z;
        minZ = z - 512;
        z = minZ + (sample & 1023);
        particle->origin.z = z;

        particle->origin.y += 4096;
        particle->anchor = &particle->origin;
    }

    return 0;
}
