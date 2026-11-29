#include "global.h"
#include "objects/sun_orb/sun_orb_effect.h"
bool32 sub_081FEA28(struct OrbitEffectManager *manager, s32 index)
{
    return (manager->activeSlots & (1 << index)) != 0;
}
