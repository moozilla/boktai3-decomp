#include "ui/town/shop_tail.h"

void SceneInputPanel_RequestAction(struct ShopTail *panel, s32 (*action)(struct ShopTail *))
{
    panel->action = action;
    panel->frame = 0;
}
