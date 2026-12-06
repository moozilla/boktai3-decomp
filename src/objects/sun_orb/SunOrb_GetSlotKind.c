#include "global.h"
#include "objects/sun_orb/sun_orb_effect.h"
#include "engine/ram.h"
// Returns the kind of sun-orb slot index or -1 (creating the manager) when none exists
void SunOrb_GetOrCreateManager(void);
s32 SunOrb_GetSlotKind(s32 index)
{
    s32 result;
    struct OrbitEffectManager *manager = (struct OrbitEffectManager *)gSlotController;
    if (manager != NULL) {
        result = manager->slots[index].params.kind;
    } else {
        SunOrb_GetOrCreateManager();
        result = -1;
    }
    return result;
}
