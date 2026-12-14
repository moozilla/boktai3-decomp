#ifndef GUARD_SHOP_TAIL_H
#define GUARD_SHOP_TAIL_H
#include "ui/town/shop.h"
#include "ui/widgets/scene_input_navigation.h"
#include "ui/widgets/scene_input_panel.h"
#include "ui/town/shop_callback.h"
void SceneInputPanel_HighlightCompare(struct SceneInputPanel *, u16 *);
void SceneInputPanel_HighlightPrompt(struct SceneInputPanel *, u16 *);
u32 SceneInput_NavigateGrid(struct SceneInputGrid *);
s32 Shop_HandleClockShortcut(struct Shop *);
s32 Shop_HandlePageKeys(struct Shop *);
void Shop_UpdateModePrompt(struct Shop *, s32);
void Shop_BeginBrowse(struct Shop *);
void Shop_ConfirmEquipmentAction(struct Shop *);
void Shop_ConfirmItemAction(struct Shop *);
void Shop_ConfirmAccessoryAction(struct Shop *);
void Shop_BeginAlternateItemSelection(struct Shop *);
void Shop_BeginAlternateSelection(struct Shop *);
s32 Shop_ClassifyEquipmentMove(struct Shop *);
s32 Shop_ClassifyItemMove(struct Shop *);
s32 Shop_ClassifyAccessoryMove(struct Shop *);
void Shop_BeginSwapTransition(struct Shop *);
void Shop_BeginPurchaseConfirmation(struct Shop *);
void Shop_BeginSaleConfirmation(struct Shop *);
void Shop_BeginThirdSelection(struct Shop *);
#endif
