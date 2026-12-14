#ifndef GUARD_SHOP_ACTIONS_H
#define GUARD_SHOP_ACTIONS_H
#include "ui/town/shop.h"
#include "ui/widgets/scene_input_panel.h"
#include "ui/widgets/scene_input_grid.h"
struct SceneInputPanel;
#include "ui/widgets/scene_input_compare.h"
struct ShopActionDefinition {
    u8 kind; /* 0x0: 0x2F uses level-derived stat value (tentative) */
    u8 element, requiredLevel;
    u8 statValue; /* 0x3: base action stat, tentative */
    u8 unknown4[2];
    u16 baseValue;
};
s32 Inventory_GetEquipmentId(u32);
s32 SceneItemValue_CalculateEquipment(u32);
struct ShopActionDefinition *Equipment_GetDefinition(u32);
s32 Inventory_GetItemId(u32);
s32 SceneItemValue_CalculateItem(u32);
u32 SceneItemValue_GetItemBaseValue(s32);
s32 Inventory_GetAccessoryId(u32);
s32 SceneItemValue_CalculateAccessory(u32);
s32 SceneItemValue_GetAccessoryBaseValue(u32);
void SceneHud_ShowFourDigits(struct SceneInputPanel *, const struct ContactPosition *, s32, u32);
void SceneHud_HideFourDigits(struct SceneInputPanel *);
s32 Shop_FindEquippedSlot(s32);
#endif
