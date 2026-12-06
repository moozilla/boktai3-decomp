#include "global.h"
#include "engine/ram.h"
#include "ui/pause/scene_hud_display.h"
// returns gFieldHud->initializationState or -1 when there is no field HUD

s32 Hud_GetInitializationState(void)
{
    if (gFieldHud == NULL)
        return -1;
    return gFieldHud->initializationState;
}
