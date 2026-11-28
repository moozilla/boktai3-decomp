#include "global.h"
#include "ui/pause/menu_prompt.h"

void Hud_SetupBackgroundLayer(struct SceneHudState *, void *, s32, s32, u32);
void StatusPanel_BeginSelection(struct SceneHudState *);
void Hud_SetUpdateCallback(struct SceneHudState *, void (*)(struct SceneHudState *));

void sub_0816A578(struct SceneHudState *p)
{
    Hud_SetupBackgroundLayer(p, p->accountLayerMap, 0, 3, p->config34);
    StatusPanel_BeginSelection(p);
    Hud_SetUpdateCallback(p, MenuPrompt_RampDisplay);
}
