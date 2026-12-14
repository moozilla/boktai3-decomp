#include "system/inventory/accessory.h"
#include "ui/town/shop_tail.h"
#include "ui/town/shop_catalog.h"
#include "ui/town/shop_item_values.h"
struct ShopPurchaseDescriptor {
    u32 prefix[3];
    u8 modifierA, unknownD[3], modifierB, unknown11[3], modifierC, unknown15[11];
};
s32 SceneInput_TickPairTransition(struct SceneInputPair *);
void Shop_PrepareEquipmentDescriptor(struct Shop *, struct ShopPurchaseDescriptor *);
void Inventory_SetEquipmentEntry(u32, struct ShopPurchaseDescriptor *);
void Inventory_SetItemId(u32, s32);
void Inventory_SetAccessoryEntry(u32, s32);
s32 Shop_TickPurchaseTransition(struct Shop *p)
{
    struct ShopPurchaseDescriptor descriptor;
    struct Shop *catalog = p;
    s32 category;
    SceneInputPanel_ResetHighlights(&p->display, &p->highlight);
    if (SceneInput_TickPairTransition(&p->transition)) {
        category = p->category;
        switch (category) {
            case 0: {
                u32 destination = p->grid.selection;
                s32 index = p->grid.savedSelection - 16;
                struct SceneValueEquipmentDefinition *definition =
                    Equipment_GetDefinition(catalog->catalog[index + catalog->page * 8]);
                descriptor = *(struct ShopPurchaseDescriptor *)definition;
                descriptor.modifierA = category;
                descriptor.modifierB = category;
                descriptor.modifierC = category;
                Shop_PrepareEquipmentDescriptor(p, &descriptor);
                Inventory_SetEquipmentEntry(destination, &descriptor);
                Inventory_GetEquipmentEntry(destination)->condition = 500;
                gGameState->solarBankBalance -= definition->baseValue;
                break;
            }
            case 1: {
                u32 destination = p->grid.selection;
                s32 index = p->grid.savedSelection - 16;
                gGameState->solarBankBalance -=
                    SceneItemValue_GetItemBaseValue(catalog->catalog[index + catalog->page * 8]);
                Inventory_SetItemId(destination, catalog->catalog[index + catalog->page * 8]);
                break;
            }
            case 2: {
                u32 destination = p->grid.selection;
                s32 index = p->grid.savedSelection - 16;
                GameState_GetAccessoryDefinition(catalog->catalog[index + catalog->page * 8]);
                Inventory_SetAccessoryEntry(destination,
                                            catalog->catalog[index + catalog->page * 8]);
                gGameState->solarBankBalance -= SceneItemValue_GetAccessoryBaseValue(
                    catalog->catalog[index + catalog->page * 8]);
                break;
            }
        }
        p->purchased = 1;
        Sound_PlaySong(0x111);
        Shop_BeginAlternateSelection(p);
    }
    return 0;
}
