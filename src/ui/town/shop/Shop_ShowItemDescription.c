#include "ui/town/shop_panel.h"
void Shop_ShowItemDescription(struct ShopPanel *panel)
{
    s32 item;
    s32 frame;
    if (panel->selection <= 15) {
        item = Inventory_GetItemId(panel->selection);
        frame = PauseDisplay_GetItemConditionFrame(panel->selection);
    } else if (panel->selection <= 23) {
        item = panel->catalog[panel->selection - 16 + panel->page * 8];
        if (item >= 0) {
            u32 condition = gItemActionDefinitions[item].conditionKey;
            frame = SHOP_BANNER_CONDITIONAL;
            if (!condition)
                frame--;
        } else
            frame = SHOP_BANNER_NO_ITEM;
    } else {
        item = -1;
        frame = SHOP_BANNER_NO_ITEM;
    }
    if (item < 0) {
        panel->display.banner.flags |= 1;
        MessageWindow_Clear();
        ScrollingDialogue_ClearScript();
    } else {
        s32 text;
        panel->display.banner.flags &= ~1;
        Anim_LoadKeyframe(&panel->display.banner, &panel->display.gridResource, (u16)frame, 1);
        MessageWindow_SetMessageTable(panel->itemText);
        MessageWindow_SetBounds(2, 16, 28, 2);
        MessageWindow_SetDisplayMode(1);
        MessageWindow_ShowMessage(item);
        text = Script_ParseStringRef(panel->itemText);
        if (gGameState->form == 6 && item == 13) {
            ScrollingDialogue_SetScript(Text_LookupString(text + SHOP_ITEM_TEXT_SPECIAL));
        } else {
            s32 context = gGameState->form;
            if (context == 0 || context == 6)
                text += SHOP_ITEM_TEXT_COUNT;
            else
                text += SHOP_ITEM_TEXT_COUNT * 2;
            ScrollingDialogue_SetScript(Text_LookupString(text + item));
        }
    }
    SceneInputPanel_ShowItemComparison(panel->comparison[0], panel->comparison[1],
                                       &panel->display.widgetResource, 0, -1);
    SceneInputPanel_ShowAttributeComparison(panel->comparison[2], panel->comparison[3],
                                            panel->comparison[4], &panel->display.widgetResource,
                                            -1);
}
