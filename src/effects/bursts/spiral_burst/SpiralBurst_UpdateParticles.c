#include "effects/bursts/spiral_burst.h"

void SpiralBurst_UpdateParticles(struct SpiralBurst *burst)
{
    u32 alive = 0;
    s32 i;

    if (burst->timer <= 11)
        Collider_Refresh(&burst->collider);
    for (i = 0; i < 8; i++) {
        if (burst->timer >= burst->particles[i].frame.motion.lifetime) {
            burst->particles[i].flags |= 1;
        } else {
            alive = 1;
            burst->particles[i].frame.motion.angle += burst->particles[i].frame.motion.angularSpeed;
            burst->particles[i].frame.motion.position.x =
                burst->origin.x +
                SpiralBurst_ScaleOffset(
                    burst->particles[i].frame.motion.radius *
                    gSineTable[(burst->particles[i].frame.motion.angle + 64) & 255]);
            burst->particles[i].frame.motion.position.z =
                burst->origin.z +
                SpiralBurst_ScaleOffset(burst->particles[i].frame.motion.radius *
                                        gSineTable[burst->particles[i].frame.motion.angle]);
            if (burst->timer >= burst->particles[i].frame.motion.riseDelay) {
                if ((burst->timer & 7) == 0 && burst->particles[i].frame.motion.angularSpeed > 2)
                    burst->particles[i].frame.motion.angularSpeed--;
                burst->particles[i].frame.motion.position.y +=
                    burst->particles[i].frame.motion.riseRate;
            }
            if (burst->particles[i].frame.motion.animationFrame == 0)
                SpriteDrawable_SelectTileFrame((struct SpriteDrawable *)&burst->particles[i],
                                               burst->resource, 12);
            else if (burst->particles[i].frame.motion.animationFrame == 4)
                SpriteDrawable_SelectTileFrame((struct SpriteDrawable *)&burst->particles[i],
                                               burst->resource, 13);
            burst->particles[i].frame.motion.animationFrame++;
            if (burst->particles[i].frame.motion.animationFrame > 7)
                burst->particles[i].frame.motion.animationFrame = 0;
        }
    }
    burst->timer++;
    if (!alive)
        Task_Kill(burst);
}
