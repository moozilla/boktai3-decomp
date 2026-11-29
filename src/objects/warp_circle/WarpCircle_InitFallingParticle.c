#include "objects/warp_circle/warp_circle.h"
#include "engine/ram.h"
void WarpCircle_InitFallingParticle(struct WarpCircleParticle *particle,
                                    struct WarpCirclePosition *position)
{
    particle->position = *position;
    {
        const u16 *random = gRandomTable;
        u32 index = gRandomIndex + 1;
        u32 sample;
        s32 coordinate;
        u32 mask31;
        index &= 1023;
        sample = random[index];
        coordinate = (u16)particle->position.x;
        coordinate -= 15;
        mask31 = 31;
        sample &= mask31;
        coordinate += sample;
        particle->position.x = coordinate;
        index += 1;
        index &= 1023;
        particle->position.y = (u16)particle->position.y + (u8)random[index];
        index += 1;
        index &= 1023;
        sample = random[index];
        coordinate = (u16)particle->position.z;
        coordinate -= 15;
        sample &= mask31;
        coordinate += sample;
        particle->position.z = coordinate;
        particle->life = 24;
        particle->velocityX = 0;
        index += 1;
        index &= 1023;
        gRandomIndex = index;
        {
            u32 sample = random[index];
            particle->velocityY = (sample & mask31) + 24;
        }
        particle->velocityZ = 0;
        particle->flags &= ~1;
        particle->enabled = 1;
    }
}