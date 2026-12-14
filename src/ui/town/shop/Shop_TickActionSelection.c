#include "gba/io_reg.h"
#include "ui/town/shop_tail.h"
s32 Shop_TickActionSelection(struct Shop *p)
{
    SceneInputPanel_HighlightCompare(&p->display, p->highlight.colors);
    if (Shop_HandleClockShortcut(p))
        return 0;
    if (Shop_HandlePageKeys(p)) {
        Shop_UpdateModePrompt(p, 1);
        return 0;
    }
    if (gPadState[0].pressed & B_BUTTON) {
        Sound_PlaySong(0xDE);
        Shop_BeginBrowse(p);
    } else if (gPadState[0].pressed & A_BUTTON) {
        switch (p->category) {
            case 0:
                Shop_ConfirmEquipmentAction(p);
                break;
            case 1:
                Shop_ConfirmItemAction(p);
                break;
            case 2:
                Shop_ConfirmAccessoryAction(p);
                break;
        }
    } else if (SceneInput_NavigateGrid(&p->grid)) {
        p->interactionFlags |= SHOP_UI_REDRAW_INFO;
        Shop_UpdateModePrompt(p, 1);
    }
    return 0;
}
