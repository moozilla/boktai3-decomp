#include "global.h"
#include "engine/engine.h"
#include "scene/areas/area_effect.h"

/* AreaEffect_SetModeFromScript: Sets the manager mode from script keyword 0x74 or defaults it to zero. */

void AreaEffect_SetModeFromScript(void)
{
    struct AreaEffectManager *manager = gAreaEffectManager;
    if (manager) {
        s32 found = Script_SeekToKeyword('t');
        if (found)
            manager->mode = Script_GetValue();
        else
            manager->mode = found;
    }
}
