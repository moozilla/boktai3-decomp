#include "global.h"
#include "engine/input.h"
#include "ui/pause/scene_hud_display.h"
s32 sub_0816E6F0(void *);
void SceneMenuPanel_ShowTimedResult(struct SceneHudState *);
void Hud_SetInteractionCallback(void *, void (*)(void), u32);
void PauseMenu_OnCharacterSelectionUpdate(struct SceneHudState *p)
{
    s32 n = sub_0816E6F0(p);
    if (n >= 0) {
        p->actionTransferBonus = n;
        Hud_SetInteractionCallback(p, SceneMenuPanel_ShowTimedResult, 1);
    }
}
