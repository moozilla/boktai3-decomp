#include "ui/town/shop_actions.h"
void Shop_RefreshAccessoryValue(struct Shop *panel)
{
    struct ContactPosition position;
    s32 kind, value, label;
    if (panel->grid.selection <= 15) {
        kind = Inventory_GetAccessoryId(panel->grid.selection);
        if (kind < 0)
            goto hidden;
        value = SceneItemValue_CalculateAccessory(panel->grid.selection);
        label = 1;
    } else if (panel->grid.selection <= 23) {
        kind = panel->catalog[panel->grid.selection - 16 + panel->page * 8];
        if (kind < 0)
            goto hidden;
        value = SceneItemValue_GetAccessoryBaseValue(kind);
        label = 0;
    } else {
        kind = -1;
        value = 0;
        label = 0;
    }
    if (kind >= 0 && value > 0) {
        SceneInput_GetGridPosition(&position, panel->grid.selection);
        SceneHud_ShowFourDigits(&panel->display, (void *)&position, value, label);
    } else {
    hidden:
        SceneHud_HideFourDigits(&panel->display);
    }
}
