#include "ui/town/shop_states.h"
void Shop_BeginPurchaseConfirmation(struct Shop *panel)
{
    SceneInput_SaveSelection(&panel->grid);
    panel->interactionFlags = 0x14;
    switch (panel->category) {
        case 0:
            SceneInputPanel_ShowDescription(panel, 0, panel->equipmentText, 0);
            break;
        case 1: {
            const void *message = panel->itemText;
            SceneInputPanel_ShowDescription(
                panel, 0, message,
                panel->catalog[panel->grid.savedSelection - 16 + panel->page * 8]);
            break;
        }
        case 2: {
            const void *message = panel->accessoryText;
            SceneInputPanel_ShowDescription(
                panel, 0, message,
                panel->catalog[panel->grid.savedSelection - 16 + panel->page * 8]);
            break;
        }
    }
    Shop_UpdateModePrompt(panel, 2);
    SceneInput_BeginChoice(&panel->display.sprites[SCENE_PANEL_PROMPT],
                           &panel->display.widgetResource, &panel->choiceSelection, 1,
                           &panel->choiceBlink);
    Shop_SetControllerCallback(panel, Shop_TickPurchaseConfirmation);
}
