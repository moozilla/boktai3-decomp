#include "effects/bursts/spiral_burst.h"
#include "engine/ram.h"
#include "engine/math/random.h"

extern s16 gSineTable[];
void DebrisMote_Create(struct ContactPosition *, struct ContactPosition *, s32, s32);

void FragmentEffect_SpawnRandomParticle(struct ContactPosition *position)
{
    struct ContactPosition velocity;
    struct ContactPosition *planar;
    s32 heading = Random_NextSample() & 255;
    s32 speed;
    {
        s32 raw = Random_NextSample() & 31;

        planar = &velocity;
        speed = raw - 16;
    }
    {
        s32 x = gSineTable[(heading + 64) & 255] * speed;

        planar->x = SpiralBurst_ScaleOffset(x);
    }
    planar->y = 0;
    planar->z = SpiralBurst_ScaleOffset(gSineTable[heading] * speed);
    velocity.y = (Random_NextSample() & 63) - 48;
    DebrisMote_Create(position, &velocity, 60, 3);
}
