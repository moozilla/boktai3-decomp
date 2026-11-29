#include "global.h"
#include "engine/ram.h"
void Hud_ResetGlobals(void)
{
    gFieldHud = 0;
    gSceneHudMode = 1;
    gInventoryUseFlags = 0;
    gHudResetFlag = 1;
}
