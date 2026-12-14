#include "ui/town/shop_states.h"
void Shop_BeginRemovalConfirmation(struct Shop *panel)
{
    SceneInput_SaveSelection(&panel->grid);
    panel->interactionFlags = 4;
    switch (panel->category) {
        case 0:
            SceneInputPanel_ShowDescription(panel, 2, panel->equipmentText, 0);
            break;
        case 1:
            SceneInputPanel_ShowDescription(panel, 2, panel->itemText, -1);
            break;
        case 2:
            SceneInputPanel_ShowDescription(panel, 2, panel->itemText, -1);
            break;
    }
    Shop_UpdateModePrompt(panel, 2);
    SceneInput_BeginChoice(&panel->display.sprites[SCENE_PANEL_PROMPT],
                           &panel->display.widgetResource, &panel->choiceSelection, 0,
                           &panel->choiceBlink);
    Shop_SetControllerCallback(panel, Shop_TickDiscardConfirmation);
}
