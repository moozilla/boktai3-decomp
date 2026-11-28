#include "global.h"
#include "ui/pause/menu_prompt.h"
#include "engine/video/render.h"

void Hud_BeginRetryPanel(struct SceneHudState *p)
{
    p->selectedQuantity = Hud_GetScaledRetryCount();
    Bg_DisableDisplay(0x200);
    Hud_InitRetryPanel(p);
}
