#ifndef GUARD_SHOP_CONTROL_H
#define GUARD_SHOP_CONTROL_H
#include "ui/town/shop.h"
#include "system/inventory/accessory.h"
#include "ui/widgets/scene_input_panel.h"
#include "ui/widgets/scene_input_navigation.h"
#include "system/game_state/game_state.h"
#include "ui/town/shop_callback.h"
#include "ui/widgets/scene_input.h"

struct ShopControlDefinition {
    u8 unknown0[6];
    u16 baseValue;
};
s32 Inventory_GetItemId(u32);
s32 Inventory_GetEquipmentId(u32);
s32 Inventory_CanAssignEquipment(u32);
s32 GameState_IsAccessorySlotEquipped(u32);
struct ShopControlDefinition *Equipment_GetDefinition(u32);
u32 SceneItemValue_GetItemBaseValue(s32);
s32 SceneItemValue_GetAccessoryBaseValue(u32);
s32 Shop_ClassifyEquipmentAction(struct Shop *);
s32 Shop_ClassifyItemAction(struct Shop *);
s32 Shop_ClassifyAccessoryAction(struct Shop *);
s32 Shop_ClassifySelectedAction(struct Shop *);
void Shop_UpdateActionPrompt(struct Shop *);
void Shop_UpdateModePrompt(struct Shop *, s32);
s32 Shop_FindActionDestination(struct Shop *);
void Shop_SelectActionDestination(struct Shop *);
void SceneInputPanel_PositionModeCursor(struct SceneInputPanel *, u32);
void SceneInput_RestoreSelection(struct SceneInputGrid *);
void SceneInput_InitGrid(struct SceneInputGrid *, u32, u32, u32, u32);
s32 Shop_FindEmptyEquipmentSlot(const void *);
s32 Shop_FindEmptyItemSlot(const void *);
s32 Shop_FindEmptyAccessorySlot(const void *);
s32 Shop_TickActionSelection(struct Shop *);
s32 Shop_HandleClockShortcut(struct Shop *);
u32 Shop_UpdateMixedCatalogCategory(struct Shop *);
s32 Shop_HandlePageKeys(struct Shop *);
void Shop_BeginTradeSelection(struct Shop *);
void Shop_BeginRearrangeSelection(struct Shop *);
void Shop_BeginSortConfirmation(struct Shop *);
void Shop_BeginDiscardSelection(struct Shop *);
void Shop_BeginPurchaseConfirmation(struct Shop *);
void Shop_BeginSaleConfirmation(struct Shop *);
void Shop_BeginReposition(struct Shop *);
void Shop_BeginRemovalConfirmation(struct Shop *);
void SceneInputPanel_HighlightMode(struct SceneInputPanel *, u16 *);
#endif
