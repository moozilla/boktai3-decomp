#include "scene/areas/area_effect.h"
u32 SunClock_GetPhase(void);
void AnimData_SelectPaletteBank(void *, u32);
void AreaEffect_UpdateGraphicsId(struct AreaEffectManager *manager)
{
    u32 id;
    switch (SunClock_GetPhase()) {
        case 3:
        case 4:
            id = 0x1C8;
            break;
        case 5:
            id = 0x1C9;
            break;
        default:
        case 0:
        case 1:
        case 2:
            id = 0x1C7;
            break;
    }
    if (manager->graphicsId != id) {
        s32 i;
        manager->graphicsId = id;
        for (i = 0; i < manager->count; i++) {
            if (manager->entries[i].hasSprite) {
                s32 j;
                for (j = 0; j < 2; j++)
                    AnimData_SelectPaletteBank(manager->entries[i].graphics[j],
                                               manager->graphicsId);
            }
        }
    }
}
