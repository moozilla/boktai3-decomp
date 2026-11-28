#include "scene/areas/area_effect.h"
s32 Script_SeekToKeyword(u32);
s32 Script_GetValue(void);
u32 Region_FindContaining(void *);
void AreaEffect_AddRectangleFromScript(void)
{
    struct AreaEffectManager *manager = gAreaEffectManager;
    if (manager) {
        if (manager->count <= 15) {
            u32 found = Script_SeekToKeyword(0x6E);
            if (found) {
                manager->entries[manager->count].tag = Script_GetValue();
            } else {
                manager->entries[manager->count].tag = found;
            }
            if (Script_SeekToKeyword(0x61)) {
                struct ContactPosition point;
                manager->entries[manager->count].xMin = Script_GetValue();
                manager->entries[manager->count].zMin = Script_GetValue();
                manager->entries[manager->count].xMax = Script_GetValue();
                manager->entries[manager->count].zMax = Script_GetValue();
                point.x = manager->entries[manager->count].xMin;
                point.y = 0;
                point.z = manager->entries[manager->count].zMin;
                manager->entries[manager->count].cachedValue = Region_FindContaining(&point);
                manager->entries[manager->count].enabled = 1;
                manager->count++;
            }
        }
    }
}
