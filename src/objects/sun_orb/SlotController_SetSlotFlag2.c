#include "global.h"
#include "objects/sun_orb/sun_orb_effect.h"
#include "engine/ram.h"
#include "engine/word_flags.h"

void SunOrb_GetOrCreateManager(void);

s32 SlotController_SetSlotFlag2(s32 index)
{
    struct OrbitEffectManager *manager = gSlotController;
    struct OrbitEffect *slot;
    s32 result;

    if (!manager) {
        SunOrb_GetOrCreateManager();
        result = -1;
    } else if (!(manager->activeSlots & (1 << index)))
        result = -1;
    else {
        slot = &manager->slots[index];
        WordFlags_Set(2, &slot->flags);
        result = 0;
    }
    return result;
}
