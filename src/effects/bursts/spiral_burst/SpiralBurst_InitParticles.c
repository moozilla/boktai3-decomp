#include "effects/bursts/spiral_burst.h"

#include "engine/math/random.h"

void SpiralBurst_InitParticles(struct SpiralBurst *burst)
{
    s32 i;
    u8 phase = Random_NextSample();

    burst->resource = AnimData_FindEntry(0x1C1E);
    for (i = 0; i < 8; i++) {
        struct SpiralParticleMotion *motion = &burst->particles[i].frame.motion;
        struct SpriteDrawable *sprite = (struct SpriteDrawable *)&burst->particles[i];

        ParticleSprite_Initialize(sprite, burst->resource, 0);
        Effect_SetOrigin(sprite, -4, -4);
        Effect_SetPalette(sprite, 1);
        motion->angle = phase + (i << 5) + (Random_NextSample() & 15);
        motion->riseRate = ((i & 3) << 1) + 3;
        motion->radius = (Random_NextSample() & 31) + 64;
        motion->riseDelay = (Random_NextSample() & 15) + 12;
        motion->angularSpeed = 7;
        motion->position.x =
            burst->origin.x +
            SpiralBurst_ScaleOffset(motion->radius * gSineTable[(motion->angle + 64) & 255]);
        motion->position.y = burst->origin.y;
        motion->position.z =
            burst->origin.z + SpiralBurst_ScaleOffset(motion->radius * gSineTable[motion->angle]);
        sprite->priority = 2;
        sprite->depthOffset = -20;
        motion->animationFrame = Random_NextSample() & 7;
        if (motion->animationFrame <= 3)
            SpriteDrawable_SelectTileFrame(sprite, burst->resource, 12);
        else
            SpriteDrawable_SelectTileFrame(sprite, burst->resource, 13);
        motion->lifetime = (Random_NextSample() & 15) + 0x38;
    }
}
