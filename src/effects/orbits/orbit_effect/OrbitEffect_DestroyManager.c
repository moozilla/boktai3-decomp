#include "global.h"
#include "engine/ram.h"
#include "objects/sun_orb/sun_orb_effect.h"

void OrbitEffect_RemoveSlot(struct OrbitEffectManager *, struct OrbitEffect *, s32);
void Sound_StopSong(u32);

u32 OrbitEffect_DestroyManager(struct OrbitEffectManager *manager)
{
    struct OrbitEffect *effect = manager->slots;
    s32 i;

    for (i = 0; i < 4; i++, effect++) {
        if (manager->activeSlots & (1 << i))
            OrbitEffect_RemoveSlot(manager, effect, i);
    }
    Sound_StopSong(0x564);
    return (u32)(gSlotController = 0);
}
