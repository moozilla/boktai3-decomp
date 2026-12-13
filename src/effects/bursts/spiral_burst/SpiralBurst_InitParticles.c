#include "effects/bursts/spiral_burst.h"

#include "engine/math/random.h"

void SpiralBurst_InitParticles(struct SpiralBurst *burst)
{
    s32 i;
    u8 phase = Random_NextSample();

    burst->resource = AnimData_FindEntry(0x1C1E);
    for (i = 0; i < 8; i++) {
        struct SpiralParticle *particle = &burst->particles[i];
        struct SpriteDrawable *sprite = &particle->sprite;

        ParticleSprite_Initialize(sprite, burst->resource, 0);
        Effect_SetOrigin(sprite, -4, -4);
        Effect_SetPalette(sprite, 1);
        particle->angle = phase + (i << 5) + (Random_NextSample() & 15);
        particle->riseRate = ((i & 3) << 1) + 3;
        particle->radius = (Random_NextSample() & 31) + 64;
        particle->riseDelay = (Random_NextSample() & 15) + 12;
        particle->angularSpeed = 7;
        sprite->position.x =
            burst->origin.x +
            SpiralBurst_ScaleOffset(particle->radius * gSineTable[(particle->angle + 64) & 255]);
        sprite->position.y = burst->origin.y;
        sprite->position.z = burst->origin.z + SpiralBurst_ScaleOffset(particle->radius *
                                                                       gSineTable[particle->angle]);
        sprite->priority = 2;
        sprite->depthOffset = -20;
        particle->animationFrame = Random_NextSample() & 7;
        if (particle->animationFrame <= 3)
            SpriteDrawable_SelectTileFrame(sprite, burst->resource, 12);
        else
            SpriteDrawable_SelectTileFrame(sprite, burst->resource, 13);
        particle->lifetime = (Random_NextSample() & 15) + 0x38;
    }
}
