#include "global.h"
#include "ui/pause/menu_prompt.h"
#include "engine/video/bg_visibility.h"

void Hud_BeginRetryPanel(struct SceneHudState *p)
{
    p->selectedQuantity = Hud_GetScaledRetryCount();
    Bg_HideLayer(BG_LAYER_1);
    Hud_InitRetryPanel(p);
}
