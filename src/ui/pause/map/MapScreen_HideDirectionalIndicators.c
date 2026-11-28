#include "global.h"
#include "engine/engine.h"
#include "ui/pause/scene_hud_display.h"

void MapScreen_HideDirectionalIndicators(struct SceneHudState *p)
{
    p->directionalIndicators[0].flags |= 1;
    p->directionalIndicators[1].flags |= 1;
    p->directionalIndicators[2].flags |= 1;
    p->directionalIndicators[3].flags |= 1;
}
