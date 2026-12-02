#include "ui/town/shop_panel.h"
void Shop_ShowConsumableDescription(struct ShopPanel *panel)
{
    s32 item;
    if (panel->selection <= 15) {
        item = *(panel->selection + gGameState->itemStorage.table160);
    } else if (panel->selection <= 23) {
        item = panel->catalog[panel->selection - 16 + panel->page * 8];
    } else
        item = -1;
    if (item < 0) {
        panel->display.banner.flags |= 1;
        MessageWindow_Clear();
        ScrollingDialogue_ClearScript();
    } else {
        s32 text;

        panel->display.banner.flags &= ~1;
        Anim_LoadKeyframe(&panel->display.banner, &panel->display.gridResource, SHOP_BANNER_PLAIN,
                          1);
        MessageWindow_SetMessageTable(panel->consumableText);
        MessageWindow_SetBounds(2, 16, 28, 2);
        ScrollingDialogue_SetNumberArgument(0, SHOP_NUMBER_MAX);
        ScrollingDialogue_SetNumberArgument(1, SHOP_NUMBER_MAX);
        MessageWindow_SetDisplayMode(1);
        MessageWindow_ShowMessage(item);
        text = Script_ParseStringRef(panel->consumableText) + SHOP_CONSUMABLE_TEXT_BASE;
        ScrollingDialogue_SetScript(Text_LookupString(text + item));
    }
    SceneInputPanel_ShowItemComparison(panel->comparison[0], panel->comparison[1],
                                       &panel->display.widgetResource, 0, item);
    SceneInputPanel_ShowAttributeComparison(panel->comparison[2], panel->comparison[3],
                                            panel->comparison[4], &panel->display.widgetResource,
                                            item);
}
