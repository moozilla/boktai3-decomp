#include "global.h"
#include "objects/sun_orb/sun_orb_effect.h"
#include "engine/ram.h"
// Returns the manager active count or -1 when the manager is missing
void SunOrb_GetOrCreateManager(void);
s32 SunOrb_GetActiveCount(void)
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
