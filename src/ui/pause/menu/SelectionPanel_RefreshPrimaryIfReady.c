#include "global.h"
#include "engine/video/render.h"
#include "ui/pause/scene_hud_display.h"

void Hud_DrawHealthMeter(struct SceneHudState *, u32, u32, u32, u32);
void SceneHud_TickWidgetSlides(struct SceneHudState *);

void SelectionPanel_RefreshPrimaryIfReady(struct SceneHudState *p)
{
    if (!(gEnginePauseFlags & 1) && p->controlMode <= 2) {
        Hud_DrawHealthMeter(p, 0, 4, 1, 1);
        SceneHud_TickWidgetSlides(p);
    }
}
