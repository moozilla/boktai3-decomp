#include "ui/town/shop_lifecycle.h"
s32 SceneInputPanel_AdjustSlidingY(struct AnimSprite *, s32, u16);
void Shop_BeginAlternateSelection(struct Shop *);
s32 Shop_TickSaleFeedback(struct Shop *p)
{
    SceneInputPanel_ResetHighlights(&p->display, &p->highlight);
    if (p->frame == 0)
        Sound_PlaySong(630);
    if (SceneInputPanel_AdjustSlidingY(&p->display.sprites[SCENE_PANEL_BUTTONS], 32, p->frame))
        Shop_BeginAlternateSelection(p);
    return 0;
}
