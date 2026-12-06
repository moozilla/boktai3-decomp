#include "global.h"
#include "objects/sun_orb/sun_orb_effect.h"
#include "engine/ram.h"
// Calls OrbitEffect_SpawnHomingTrail on slot index of the global manager
void OrbitEffect_SpawnHomingTrail(struct OrbitEffect *, s32);

s32 SunOrb_SpawnHomingTrail(s32 index, s32 arg)
{
    struct OrbitEffectManager *manager = (struct OrbitEffectManager *)gSlotController;
    s32 result;
    if (manager != NULL) {
        OrbitEffect_SpawnHomingTrail(&manager->slots[index], arg);
        result = 0;
    } else {
        result = -1;
    }
    return result;
}
