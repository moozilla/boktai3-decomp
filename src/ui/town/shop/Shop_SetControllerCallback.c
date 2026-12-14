#include "ui/town/shop_control.h"
void Shop_SetControllerCallback(void *owner, ShopCallback callback)
{
    struct Shop *view = owner;
    view->callback = callback;
    view->frame = 0xFFFF;
}
