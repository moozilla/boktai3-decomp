#include "global.h"
#include "engine/engine.h"
#include "ui/pause/scene_hud_display.h"

void PauseMenu_RemoveHeaderAnimation(struct SceneHudState *p)
{
    Anim_Remove(&p->controlAnimation);
}
