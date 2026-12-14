#include "ui/town/shop_panel.h"
void Shop_ShowAccessoryDescription(struct Shop *panel)
{
    s32 item;
    if (panel->grid.selection <= 15) {
        item = *(gGameState->accessoryIds + panel->grid.selection);
    } else if (panel->grid.selection <= 23) {
        item = panel->catalog[panel->grid.selection - 16 + panel->page * 8];
    } else
        item = -1;
    if (item < 0) {
        panel->display.sprites[SCENE_PANEL_BANNER].flags |= 1;
        MessageWindow_Clear();
        ScrollingDialogue_ClearScript();
    } else {
        s32 text;

        panel->display.sprites[SCENE_PANEL_BANNER].flags &= ~1;
        Anim_LoadKeyframe(&panel->display.sprites[SCENE_PANEL_BANNER], &panel->display.gridResource,
                          SHOP_BANNER_PLAIN, 1);
        MessageWindow_SetMessageTable(panel->accessoryText);
        MessageWindow_SetBounds(2, 16, 28, 2);
        ScrollingDialogue_SetNumberArgument(0, SHOP_NUMBER_MAX);
        ScrollingDialogue_SetNumberArgument(1, SHOP_NUMBER_MAX);
        MessageWindow_SetDisplayMode(1);
        MessageWindow_ShowMessage(item);
        text = Script_ParseStringRef(panel->accessoryText) + SHOP_ACCESSORY_TEXT_BASE;
        ScrollingDialogue_SetScript(Text_LookupString(text + item));
    }
    SceneInputPanel_ShowItemComparison(&panel->display.sprites[SCENE_PANEL_COMPARISON],
                                       &panel->display.sprites[SCENE_PANEL_COMPARISON + 1 * 3],
                                       &panel->display.widgetResource, 0, item);
    SceneInputPanel_ShowAttributeComparison(&panel->display.sprites[SCENE_PANEL_COMPARISON + 2 * 3],
                                            &panel->display.sprites[SCENE_PANEL_COMPARISON + 3 * 3],
                                            &panel->display.sprites[SCENE_PANEL_COMPARISON + 4 * 3],
                                            &panel->display.widgetResource, item);
}
