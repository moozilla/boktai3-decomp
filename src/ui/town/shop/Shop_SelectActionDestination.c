#include "ui/town/shop_control.h"
void Shop_SelectActionDestination(struct ShopControlView *panel)
{
    short destination = panel->destination;
    u32 column;
    panel->grid.selection = destination;
    column = destination & 3;
    panel->grid.cursorX = column + 4;
    panel->grid.cursorY = panel->grid.selection >> 2;
}
