#include "ui/town/shop_catalog.h"
static const s8 sShopItemCatalogKinds[] = {1, 13, 20, 19, 22, 25, 26, -1,
                                           3, 6,  15, 17, 16, 23, 24, 18};
void Shop_BuildUnlockedItemCatalog(struct ShopScriptCatalog *p)
{
    s32 page;
    s32 i;
    p->page = 0;
    p->pageCount = 2;
    for (page = 0; page < p->pageCount; page++) {
        for (i = 0; i < 8; i++) {
            s32 kind = sShopItemCatalogKinds[page * 8 + i];
            u32 enabled;
            ((u8 *)p->catalog)[page * 8 + i] = -1;
            if (kind >= 0) {
                if (kind < 32)
                    enabled = gGameState->unlockedItems[0] & (1 << kind);
                else
                    enabled = gGameState->unlockedItems[1] & (1 << (kind - 32));
                if (enabled)
                    p->catalog[page * 8 + i] = kind;
            }
        }
    }
    for (; page <= 6; page++) {
        for (i = 0; i < 8; i++)
            p->catalog[page * 8 + i] = -1;
    }
    if (Script_SeekToKeyword(0x69))
        p->itemText = Script_GetTextSourcePc();
}
