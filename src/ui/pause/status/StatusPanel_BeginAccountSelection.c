#include "global.h"
#include "ui/pause/menu_prompt.h"
// sets up the account background layer begins the selection and installs MenuPrompt_RampDisplay as update callback

void Hud_SetupBackgroundLayer(struct SceneHudState *, void *, s32, s32, u32);
void StatusPanel_BeginSelection(struct SceneHudState *);
void Hud_SetUpdateCallback(struct SceneHudState *, void (*)(struct SceneHudState *));

void StatusPanel_BeginAccountSelection(struct SceneHudState *p)
{
    Hud_SetupBackgroundLayer(p, p->accountLayerMap, 0, 3, p->config34);
    StatusPanel_BeginSelection(p);
    Hud_SetUpdateCallback(p, MenuPrompt_RampDisplay);
}
