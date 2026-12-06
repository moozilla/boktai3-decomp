#include "global.h"
#include "objects/sun_orb/sun_orb_effect.h"
// Tests a slot bit in the manager activeSlots mask
bool32 SunOrb_IsSlotActive(struct OrbitEffectManager *manager, s32 index)
{
    return (manager->activeSlots & (1 << index)) != 0;
}
