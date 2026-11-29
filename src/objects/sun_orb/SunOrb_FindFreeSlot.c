#include "global.h"
#include "objects/sun_orb/sun_orb_effect.h"

struct OrbitEffect *SunOrb_FindFreeSlot(struct OrbitEffectManager *manager, s32 *out)
{
    struct OrbitEffect *slot = manager->slots;
    s32 i;

    for (i = 0; i < 4; i++, slot++) {
        if (!(manager->activeSlots & (1 << i))) {
            *out = i;
            return slot;
        }
    }
    return 0;
}
