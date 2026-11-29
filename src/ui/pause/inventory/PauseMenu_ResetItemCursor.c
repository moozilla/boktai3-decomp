#include "global.h"
#include "ui/pause/scene_hud_display.h"
void Hud_SetGridPosition(void *, int, int);
void PauseMenu_ResetItemCursor(struct SceneHudState *p)
{
    Hud_SetGridPosition(p->actionInput, 0, 0);
}
