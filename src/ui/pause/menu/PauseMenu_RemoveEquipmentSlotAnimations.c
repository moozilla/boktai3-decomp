#include "global.h"
#include "engine/engine.h"
#include "ui/pause/scene_hud_display.h"

void PauseMenu_RemoveEquipmentSlotAnimations(struct SceneHudState *p)
{
    s32 i;
    for (i = 0; i < 3; i++)
        Anim_Remove(&p->countdownDigits[i]);
}
