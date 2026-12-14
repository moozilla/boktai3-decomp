#include "ui/town/shop_states.h"
void Shop_BeginSaleConfirmation(struct Shop *panel)
{
    SceneInput_SaveSelection(&panel->grid);
    panel->interactionFlags = 0x14;
    switch (panel->category) {
        case 0:
            SceneInputPanel_ShowDescription(panel, 1, panel->equipmentText, 0);
            break;
        case 1: {
            SceneInputPanel_ShowDescription(panel, 1, panel->itemText,
                                            Inventory_GetItemId(panel->grid.savedSelection));
            break;
        }
        case 2: {
            SceneInputPanel_ShowDescription(
                panel, 1, panel->accessoryText,
                *(gGameState->accessoryIds + panel->grid.savedSelection));
            break;
        }
    }
    Shop_UpdateModePrompt(panel, 2);
    SceneInput_BeginChoice(&panel->display.sprites[SCENE_PANEL_PROMPT],
                           &panel->display.widgetResource, &panel->choiceSelection, 0,
                           &panel->choiceBlink);
    Shop_SetControllerCallback(panel, Shop_TickSaleConfirmation);
}
