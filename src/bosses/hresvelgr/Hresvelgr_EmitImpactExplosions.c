#include "global.h"
#include "bosses/hresvelgr/hresvelgr_projectile.h"
#include "engine/math/monster_particle_random.h"

// confidence=low: emits one centered explosion and seven offset explosions.

u8 *ExplosionEffect_CreateConfigured(void *, u32, s32, s32, s32, s32, s32, u32);

void Hresvelgr_EmitImpactExplosions(struct HresvelgrProjectile *projectile)
{
    struct HresvelgrProjectilePool *pool = gHresvelgrProjectilePool;
    struct ContactPosition position;
    s32 i;

    for (i = 0; i < 8; i++) {
        struct ContactPosition *spawn = &position;
        s32 minimumOffset = -256;

        position = projectile->precisePosition;
        if (i > 0) {
            const u16 *table = gRandomTable;
            u32 *index = &gRandomIndex;
            s32 sample, dz;

            *index = (*index + 1) & 1023;
            PARTICLE_RANDOM_READ_SAMPLE(sample, table, *index);
            spawn->x += ((sample >> 3) % 512) + minimumOffset;
            *index = (*index + 1) & 1023;
            PARTICLE_RANDOM_READ_SAMPLE(dz, table, *index);
            spawn->z += ((dz >> 3) & 512) + minimumOffset;
        }
        ExplosionEffect_CreateConfigured(&position, 16, pool->explosionParameterA,
                                         pool->explosionParameterB, 0x40000,
                                         pool->explosionParameterC, 0, i * 8);
    }
}
