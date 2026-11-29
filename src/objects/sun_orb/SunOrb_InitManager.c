#include "global.h"
#include "objects/sun_orb/sun_orb_effect.h"
#include "engine/ram.h"
void OrbitEffect_InitSlot(struct OrbitEffectManager *, struct OrbitEffect *, s32);
void AnimData_Load(u8 *, u32);
u32 SceneActors_GetBySlot(u32);
u32 SunOrb_InitManager(struct OrbitEffectManager *manager)
{
    struct OrbitEffect *slot;
    s32 i;
    gSlotController = (u8 *)manager;
    manager->activeSlots = 0;
    slot = manager->slots;
    i = 0;
    do {
        OrbitEffect_InitSlot(manager, slot, i);
        i++;
        slot++;
    } while (i < 4);
    AnimData_Load(manager->animation, 0x3641);
    manager->target = (struct OrbitEffectTarget *)SceneActors_GetBySlot(7);
    return 0;
}
