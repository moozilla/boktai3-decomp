#include "ui/town/shop_catalog.h"
static const s8 sShopEquipmentCatalogKinds[] = {
    0,  1,  2,  3,  4,  -1, -1, -1, 5,  6,  7,  8,  9,  10, 11, -1, 12, 13, 14, 15, 16, 17, 18, -1,
    19, 20, 21, 22, 23, 24, 25, -1, 26, 27, 28, 29, 30, 31, 32, 33, 34, 35, 36, 38, 39, -1, -1, -1};
void Shop_BuildUnlockedEquipmentCatalog(struct ShopScriptCatalog *p)
{
    s32 page;
    s32 i;
    p->page = 0;
    p->pageCount = 6;
    for (page = 0; page < p->pageCount; page++) {
        for (i = 0; i < 8; i++) {
            s32 kind = sShopEquipmentCatalogKinds[page * 8 + i];
            u32 enabled;
            ((u8 *)p->catalog)[page * 8 + i] = -1;
            if (kind >= 0) {
                if (kind < 32)
                    enabled = gGameState->unlockedEquipment[0] & (1 << kind);
                else
                    enabled = gGameState->unlockedEquipment[1] & (1 << (kind - 32));
                if (enabled)
                    p->catalog[page * 8 + i] = kind;
            }
        }
    }
    for (; page <= 6; page++) {
        for (i = 0; i < 8; i++)
            p->catalog[page * 8 + i] = -1;
    }
    if (Script_SeekToKeyword(0x77))
        p->equipmentText = Script_GetTextSourcePc();
    if (Script_SeekToKeyword(0x63)) {
        p->equipmentLabel = Script_GetTextSourcePc();
        if (p->equipmentLabel)
            p->equipmentLabel =
                (u32)Text_LookupString(Script_ParseStringRef((void *)p->equipmentLabel) + 1);
    }
}
