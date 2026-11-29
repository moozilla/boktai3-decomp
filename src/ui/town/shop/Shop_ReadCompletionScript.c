#include "ui/town/shop_lifecycle.h"
void Shop_ReadCompletionScript(struct ShopLifecycle *p)
{
    s32 result = Script_SeekToKeyword('e');
    if (result)
        p->completionScript = Script_GetValue();
    else
        p->completionScript = 0;
}
