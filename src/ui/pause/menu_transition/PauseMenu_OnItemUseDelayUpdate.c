#include "global.h"
#include "ui/pause/scene_hud_display.h"
s32 PauseMenu_TickPaletteBlend(struct SceneHudState *);
void MenuTransition_UpdateTimedMessage(struct SceneHudState *);
void Hud_SetInteractionCallback(struct SceneHudState *, void (*)(struct SceneHudState *), u32);
void PauseMenu_OnItemUseDelayUpdate(struct SceneHudState *p)
{
    if (p->actionTransferDelay <= 15)
        p->actionTransferDelay++;
    else if (PauseMenu_TickPaletteBlend(p) != 0)
        Hud_SetInteractionCallback(p, MenuTransition_UpdateTimedMessage, 1);
}
