#include "effects/bursts/radial_burst.h"
#include "engine/math/random.h"

void RadialBurstEffect_UpdateParticle(struct RadialBurstParticle *,
                                      const struct SpriteEffectTileResource *);

void RadialBurstEffect_StartBurst(struct RadialBurst *owner, struct ContactPosition *origin)
{
    u32 angle = (u8)Random_NextSample();
    s32 i;

    for (i = 0; i < 12; i++) {
        struct RadialBurstParticle *particle = &owner->emitter.particles[i];
        particle->active = 1;
        particle->angle = (Random_NextSample() & 15) + angle - 9;
        particle->speed = (Random_NextSample() & 15) + 25;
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
