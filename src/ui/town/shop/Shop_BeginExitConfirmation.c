#include "ui/town/shop_states.h"
void Shop_BeginExitConfirmation(struct Shop *panel)
{
    panel->interactionFlags = 0;
    switch (panel->category) {
        case 0:
            SceneInputPanel_ShowDescription(panel, 3, panel->equipmentText, -1);
            break;
        case 1:
            SceneInputPanel_ShowDescription(panel, 3, panel->itemText, -1);
            break;
        case 2:
            SceneInputPanel_ShowDescription(panel, 3, panel->itemText, -1);
            break;
    }
    Shop_UpdateModePrompt(panel, 3);
    SceneInput_BeginChoice(&panel->display.sprites[SCENE_PANEL_PROMPT],
                           &panel->display.widgetResource, &panel->choiceSelection, 1,
                           &panel->choiceBlink);
    Shop_SetControllerCallback(panel, Shop_TickResetConfirmation);
}
