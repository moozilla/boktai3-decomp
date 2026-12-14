#include "global.h"
#include "engine/engine.h"
#include "scene/areas/area_effect.h"
void *AreaEffect_Create(s32, s32);
void *AreaEffect_CreateLink(s32, s32);
/* A script command (actor_registry key 5CCC). Its two arguments are passed through to
 * AreaEffect_Initialize, which takes neither. */
void *AreaEffect_CreateOnce(s32 ignoredA, s32 ignoredB)
{
    void *manager = gAreaEffectManager;
    if (manager == NULL) {
        if ((gEngineFlags & 0x800) == 0)
            manager = AreaEffect_Create(ignoredA, ignoredB);
        else
            manager = AreaEffect_CreateLink(ignoredA, ignoredB);
    }
    return manager;
}
