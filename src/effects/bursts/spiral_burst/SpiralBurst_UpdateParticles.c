#include "effects/bursts/spiral_burst.h"

void SpiralBurst_UpdateParticles(struct SpiralBurst *burst)
{
    u32 alive = 0;
    s32 i;

    if (burst->timer <= 11)
        Collider_Refresh(&burst->collider);
    for (i = 0; i < 8; i++) {
        if (burst->timer >= burst->particles[i].lifetime) {
            burst->particles[i].sprite.flags |= 1;
        } else {
            alive = 1;
            burst->particles[i].angle += burst->particles[i].angularSpeed;
            burst->particles[i].sprite.position.x =
                burst->origin.x +
                SpiralBurst_ScaleOffset(burst->particles[i].radius *
                                        gSineTable[(burst->particles[i].angle + 64) & 255]);
            burst->particles[i].sprite.position.z =
                burst->origin.z + SpiralBurst_ScaleOffset(burst->particles[i].radius *
                                                          gSineTable[burst->particles[i].angle]);
            if (burst->timer >= burst->particles[i].riseDelay) {
                if ((burst->timer & 7) == 0 && burst->particles[i].angularSpeed > 2)
                    burst->particles[i].angularSpeed--;
                burst->particles[i].sprite.position.y += burst->particles[i].riseRate;
            }
            if (burst->particles[i].animationFrame == 0)
                SpriteDrawable_SelectTileFrame(&burst->particles[i].sprite, burst->resource, 12);
            else if (burst->particles[i].animationFrame == 4)
                SpriteDrawable_SelectTileFrame(&burst->particles[i].sprite, burst->resource, 13);
            burst->particles[i].animationFrame++;
            if (burst->particles[i].animationFrame > 7)
                burst->particles[i].animationFrame = 0;
        }
    }
    burst->timer++;
    if (!alive)
        Task_Kill(burst);
}
