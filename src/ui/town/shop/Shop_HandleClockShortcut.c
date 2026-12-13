#include "ui/town/shop_control.h"
#include "ui/menu_sounds.h"
#include "gba/io_reg.h"
s32 Shop_HandleClockShortcut(struct ShopControlView *panel)
{
    if (gPadState[0].held & SELECT_BUTTON) {
        panel->interactionFlags |= SHOP_UI_CLOCK;
        if (gPadState[0].pressed & A_BUTTON) {
            Sound_PlaySong(SE_MENU_CURSOR);
            panel->clockMode++;
            if (panel->clockMode > 2)
                panel->clockMode = 0;
        }
        return 1;
    }
    panel->interactionFlags &= ~SHOP_UI_CLOCK;
    return 0;
}
