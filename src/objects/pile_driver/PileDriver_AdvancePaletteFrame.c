#include "objects/pile_driver/pile_driver_effects.h"
s32 PileDriver_AdvancePaletteFrame(struct PileDriverMainSprite *sprite)
{
    u32 frame;
    sprite->phaseCounter++;
    if (sprite->phaseCounter > 129)
        sprite->phaseCounter = 0;
    frame = sprite->phaseCounter;
    if (frame <= 29)
        return 0;
    if (frame <= 39)
        return 1;
    if (frame <= 49)
        return 2;
    if (frame <= 109)
        return 3;
    if (frame <= 119)
        return 2;
    return 1;
}
