#include "objects/solar_roots/solar_root.h"

void *SceneActors_GetBySlot(s32);
s32 Hresvelgr_BindSolarRootManager(void *, void *);

s32 SolarRoot_InitManager(struct SolarRootManager *manager)
{
    manager->count = 0;
    manager->source = SceneActors_GetBySlot(1);
    return Hresvelgr_BindSolarRootManager(manager->source, manager);
}
