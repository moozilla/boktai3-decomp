#ifndef GUARD_SHOP_STATES_H
#define GUARD_SHOP_STATES_H
#include "ui/town/shop.h"
#include "ui/town/shop_control.h"
struct Shop;
struct ShopAccessorySlot {
    u8 unknown0[0x160];
    s16 id;
};
void SceneInput_SaveSelection(struct SceneInputGrid *);
void Shop_BeginActionSelection(struct Shop *, s32);
void SceneInputPanel_ShowDescription(struct Shop *, s32, const void *, s32);
s32 Shop_TickModeMenu(struct Shop *);
s32 Shop_TickMoveSelection(struct Shop *);
s32 Shop_TickResetConfirmation(struct Shop *);
s32 Shop_TickPurchaseConfirmation(struct Shop *);
s32 Shop_TickPurchaseTransition(struct Shop *);
s32 sub_080624C8(struct Shop *);
s32 Shop_TickSaleConfirmation(struct Shop *);
s32 Shop_TickSaleTransition(struct Shop *);
s32 Shop_TickSaleFeedback(struct Shop *);
s32 Shop_TickDiscardConfirmation(struct Shop *);
s32 Shop_TickDiscardTransition(struct Shop *);
s32 Shop_TickSwapTransition(struct Shop *);
void Shop_BeginEquipmentSwapPair(struct Shop *);
void Shop_BeginEquipmentSpecialMove(struct Shop *);
void Shop_BeginEquipmentRemoveMove(struct Shop *);
void Shop_BeginEquipmentCatalogMove(struct Shop *);
void Shop_BeginAccessoryRemoveMove(struct Shop *);
void Shop_BeginAccessorySwapPair(struct Shop *);
void Shop_BeginAccessorySpecialMove(struct Shop *);
void Shop_BeginAccessoryCatalogMove(struct Shop *);
void Shop_BeginItemRemoveMove(struct Shop *);
void Shop_BeginItemSwapPair(struct Shop *);
void Shop_BeginItemSpecialMove(struct Shop *);
void Shop_BeginItemCatalogMove(struct Shop *);
#endif
