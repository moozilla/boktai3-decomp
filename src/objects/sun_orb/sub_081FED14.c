#include "global.h"
#include "objects/sun_orb/sun_orb_effect.h"
#include "engine/ram.h"
void OrbitEffect_SpawnHomingTrail(struct OrbitEffect *, s32);

s32 sub_081FED14(s32 index, s32 arg)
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
