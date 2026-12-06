#include "global.h"
#include "engine/ram.h"
#include "ui/pause/scene_hud_display.h"
// sets storedEnergyFlash to 4 when the field HUD is in control mode 1 or 2

void Hud_FlashStoredEnergy(void)
{
    struct SceneHudState *hud = gFieldHud;
    if (hud) {
        if (hud->controlMode == 1 || hud->controlMode == 2)
            hud->storedEnergyFlash = 4;
    }
}
