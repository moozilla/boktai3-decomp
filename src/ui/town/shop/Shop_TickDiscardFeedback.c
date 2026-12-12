#include "ui/town/shop_lifecycle.h"
s32 SceneInputPanel_AdjustSlidingY(struct AnimSprite *, s32, u16);
void Shop_BeginAlternateAccessorySelection(struct ShopTail *);
s32 Shop_TickDiscardFeedback(struct ShopTail *p)
{
    SceneInputPanel_ResetHighlights(&p->display, &p->highlight);
    if (p->frame == 0)
        Sound_PlaySong(270);
    if (SceneInputPanel_AdjustSlidingY(&p->display.buttons[3], 104, p->frame))
        Shop_BeginAlternateAccessorySelection(p);
    return 0;
}
