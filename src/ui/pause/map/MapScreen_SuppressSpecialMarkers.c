#include "global.h"
#include "engine/ram.h"
#include "ui/pause/scene_hud_display.h"

void MapScreen_SuppressSpecialMarkers(void)
{
    if (gFieldHud)
        ((struct SceneHudState *)gFieldHud)->hideSpecialMarkers = 1;
}
