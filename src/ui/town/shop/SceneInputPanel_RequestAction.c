#include "ui/town/shop_tail.h"

void SceneInputPanel_RequestAction(struct Shop *panel, s32 (*action)(struct Shop *))
{
    panel->action = action;
    panel->frame = 0;
}
