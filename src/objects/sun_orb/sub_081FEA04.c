#include "global.h"
#include "objects/sun_orb/sun_orb_effect.h"
#include "engine/ram.h"
void SunOrb_GetOrCreateManager(void);
s32 sub_081FEA04(void)
{
    s32 result;
    struct OrbitEffectManager *manager = (struct OrbitEffectManager *)gSlotController;
    if (manager != NULL) {
        result = manager->count;
    } else {
        SunOrb_GetOrCreateManager();
        result = -1;
    }
    return result;
}
