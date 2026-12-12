#include "effects/bursts/radial_burst.h"
#include "engine/math/monster_particle_random.h"

void RadialBurstEffect_UpdateParticle(struct RadialBurstParticle *,
                                      const struct SpriteEffectTileResource *);

void RadialBurstEffect_StartBurst(struct RadialBurst *owner, struct ContactPosition *origin)
{
    u32 angle;
    s32 i;

    gRandomIndex = (gRandomIndex + 1) & 1023;
    angle = (u8)((const u16 *)RANDOM_TABLE_ADDR)[gRandomIndex];

    for (i = 0; i < 12; i++) {
        struct RadialBurstParticle *particle = &owner->emitter.particles[i];
        u16 index;
        u16 sample;
        const u16 *cursor;

        particle->active = 1;
        cursor = (const u16 *)RANDOM_TABLE_ADDR;
        index = (gRandomIndex + 1) & 1023;
        sample = cursor[index];
        particle->angle = (sample & 15) + angle - 9;

        index = (index + 1) & 1023;
        gRandomIndex = index;
        cursor = ParticleRandom_SampleAddress(cursor, index);
        sample = *cursor;
        particle->speed = (sample & 15) + 25;

        particle->vector.velocity.x =
            SpiralBurst_ScaleOffset(particle->speed * gSineTable[(particle->angle + 64) & 255]);
        particle->vector.velocity.y = 0;
        particle->vector.velocity.z =
            SpiralBurst_ScaleOffset(particle->speed * gSineTable[particle->angle]);

        particle->update = RadialBurstEffect_UpdateParticle;
        particle->timer = 0;
        particle->drawable.flags &= ~1;
        SpriteDrawable_SelectTileFrame(&particle->drawable, owner->emitter.graphics,
                                       particle->tile);
        particle->drawable.position.x = origin->x + particle->vector.velocity.x;
        particle->drawable.position.y = origin->y;
        particle->drawable.position.z = origin->z + particle->vector.velocity.z;
        particle->drawable.priority = 1;
        angle = (angle + 24) & 255;
    }
    owner->emitter.particlesActive = 1;
}
