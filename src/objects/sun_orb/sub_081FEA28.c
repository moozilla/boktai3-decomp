#include "global.h"
#include "objects/sun_orb/sun_orb_effect.h"
bool32 sub_081FEA28(struct OrbitEffectManager *manager, s32 index)
{
    bool32 used = manager->activeSlots & (1 << index);
    if (used)
        used = TRUE;
    return used;
}
