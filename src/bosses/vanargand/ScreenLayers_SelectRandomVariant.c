#include "bosses/vanargand/scene_departure_display.h"
#include "engine/ram.h"

extern const u16 gEffectRandomSamples[];

void ScreenLayers_SelectRandomVariant(struct DepartureActor *actor)
{
    u32 mask;
    switch (actor->effectEnabled) {
        case 1:
            mask = 1;
            break;
        case 2:
            mask = 3;
            break;
        case 3:
            mask = 7;
            break;
        case 0:
        default:
            mask = 0;
            break;
    }
    gEffectRandomTableIndex = (gEffectRandomTableIndex + 1) & 0x3FF;
    {
        u32 value = gEffectRandomSamples[gEffectRandomTableIndex];
        actor->jitter = value & mask;
    }
}
