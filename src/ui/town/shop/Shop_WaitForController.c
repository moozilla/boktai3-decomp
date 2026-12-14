#include "ui/town/shop_lifecycle.h"
s32 Shop_RunController(struct Shop *);
void SceneInputPanel_RequestAction(struct Shop *, s32 (*)(struct Shop *));
s32 Shop_WaitForController(struct Shop *p)
{
    if (p->frame > 31)
        SceneInputPanel_RequestAction(p, Shop_RunController);
    return 0;
}
