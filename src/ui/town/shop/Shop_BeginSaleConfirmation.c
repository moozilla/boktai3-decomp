#include "ui/town/shop_states.h"
void Shop_BeginSaleConfirmation(struct ShopControlView *panel)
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
            SceneInputPanel_ShowDescription(panel, 1, panel->consumableText,
                                            *(panel->grid.savedSelection + gGameState->itemStorage.table160));
            break;
        }
    }
    Shop_UpdateModePrompt(panel, 2);
    SceneInput_BeginChoice(&panel->display.prompt, &panel->display.widgetResource,
                           &panel->choiceValue, 0, &panel->choiceBlink);
    Shop_SetControllerCallback(panel, Shop_TickSaleConfirmation);
}
