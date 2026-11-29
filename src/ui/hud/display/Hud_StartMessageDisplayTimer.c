#include "global.h"
#include "engine/ram.h"
#include "ui/pause/scene_hud_display.h"
void Hud_StartMessageDisplayTimer(void)
{
    struct SceneHudState *hud = gFieldHud;
    if (hud)
        hud->messageDisplayTimer = 90;
}
