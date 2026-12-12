#include "ui/town/shop_control.h"
#include "ui/menu_sounds.h"
#include "gba/io_reg.h"
static inline s32 Shop_TurnPage(struct ShopControlView *panel)
{
    Sound_PlaySong(SE_MENU_PAGE);
    panel->interactionFlags |= SHOP_UI_REDRAW_GRID;
    Shop_UpdateMixedCatalogCategory(panel);
    return 1;
}
s32 Shop_HandlePageKeys(struct ShopControlView *panel)
{
    if (panel->interactionFlags & SHOP_UI_PAGING) {
        if (gPadState[0].pressed & L_BUTTON) {
            u32 page = panel->page;
            if (page == 0)
                page = panel->pageCount;
            panel->page = page - 1;
            return Shop_TurnPage(panel);
        }
        if (gPadState[0].pressed & R_BUTTON) {
            s32 current = panel->page;
            if (current < panel->pageCount - 1)
                panel->page = current + 1;
            else
                panel->page = 0;
            return Shop_TurnPage(panel);
        }
    }
    return 0;
}
