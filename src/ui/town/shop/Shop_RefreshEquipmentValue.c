#include "ui/town/shop_actions.h"
void Shop_RefreshEquipmentValue(struct Shop *panel)
{
    struct ContactPosition position;
    s32 kind, value, label;
    switch (panel->mode) {
        case 4:
        case 5:
            if (panel->grid.selection <= 15) {
                kind = Inventory_GetEquipmentId(panel->grid.selection);
                value = SceneItemValue_CalculateEquipment(panel->grid.selection);
                label = 1;
                break;
            } else if (panel->grid.selection <= 23) {
                kind = panel->catalog[panel->page * 8 + (panel->grid.selection - 16)];
                if (kind >= 0) {
                    value = Equipment_GetDefinition(kind)->baseValue;
                    label = 0;
                    break;
                }
            }
        default:
            kind = 255;
            value = 0;
            label = 0;
            break;
    }
    if (kind != 255 && value > 0) {
        SceneInput_GetGridPosition(&position, panel->grid.selection);
        SceneHud_ShowFourDigits(&panel->display, &position, value, label);
    } else
        SceneHud_HideFourDigits(&panel->display);
}
