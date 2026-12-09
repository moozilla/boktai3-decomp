#include "ui/town/shop_catalog.h"
static const s8 sShopConsumableCatalogKinds[] = {0,  1,  11, 14, 15, 16, 17, -1,
                                                 27, 28, 29, 30, 38, 39, 40, 41};
void Shop_BuildConsumableCatalog(struct ShopScriptCatalog *p)
{
    s32 page;
    s32 i;
    p->page = 0;
    p->pageCount = 2;
    for (page = 0; page < p->pageCount; page++) {
        for (i = 0; i < 8; i++) {
            s32 kind = sShopConsumableCatalogKinds[page * 8 + i];
            p->catalog[page * 8 + i] = kind;
        }
    }
    for (; page <= 6; page++) {
        for (i = 0; i < 8; i++)
            p->catalog[page * 8 + i] = -1;
    }
    if (Script_SeekToKeyword(0x61))
        p->consumableText = Script_GetTextSourcePc();
}
