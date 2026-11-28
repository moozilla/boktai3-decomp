#include "global.h"
#include "engine/engine.h"
#include "ui/pause/scene_hud_display.h"

void MapScreen_StepDirectionalIndicators(struct SceneHudState *p)
{
    s32 i;

    for (i = 0; i < 4; i++)
        Anim_Step(&p->directionalIndicators[i], &p->widgetResource[0x20]);
}
