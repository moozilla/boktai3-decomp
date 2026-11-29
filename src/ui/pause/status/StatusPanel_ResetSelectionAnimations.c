#include "global.h"
#include "ui/pause/scene_hud_display.h"

s32 Anim_LoadKeyframe(void *, void *, u32, u32);

void StatusPanel_ResetSelectionAnimations(struct SceneHudState *p)
{
    s32 i;

    for (i = 0; i < 3; i++)
        p->accountCountDigits[i].flags &= ~1;
    Anim_LoadKeyframe(&p->accountCountDigits[0], &p->accountResource, p->selectedQuantity + 9, 1);
    Anim_LoadKeyframe(&p->accountCountDigits[1], &p->accountResource, 10, 1);
    Anim_LoadKeyframe(&p->accountCountDigits[2], &p->accountResource, 10, 1);
}
