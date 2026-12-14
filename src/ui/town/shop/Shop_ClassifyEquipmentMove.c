#include "ui/town/shop_actions.h"
s32 Shop_ClassifyEquipmentMove(struct Shop *panel)
{
    u8 saved = panel->grid.savedSelection;
    u32 current;
    if (saved <= 15) {
        s32 oldKind, newKind;
        current = panel->grid.selection;
        if (saved == current)
            return 0;
        oldKind = Inventory_GetEquipmentId(saved);
        newKind = Inventory_GetEquipmentId(current);
        if (oldKind == 255 && newKind == 255)
            return 0;
        if (panel->mode == 1)
            return 1;
    } else {
        if (panel->grid.selection == saved) {
            u32 fallback = (u16)panel->destination;
            u32 column;
            panel->grid.selection = fallback;
            column = 3;
            column &= fallback;
            panel->grid.cursorX = column + 4;
            panel->grid.cursorY = panel->grid.selection >> 2;
            return 4;
        }
        if (panel->grid.selection <= 15) {
            current = panel->grid.selection;
            if (Inventory_GetEquipmentId(current) == 255)
                return 4;
        }
    }
    return 0;
}
