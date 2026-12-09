#ifndef GUARD_SHOP_PANEL_H
#define GUARD_SHOP_PANEL_H
#include "ui/widgets/scene_input_panel.h"
#include "ui/town/shop_item_values.h"
struct ShopPanel {
    struct SceneInputPanel display;
    struct AnimSprite comparison[5][3];
    u32 unknown1A88;
    const void *equipmentText;
    const void *unknown1A90;
    const void *itemText;
    const void *consumableText;
    u8 descriptionState[0x14];
    u8 page;
    u8 unknown1AB1[2];
    /* Phase workspace: overlaps the transition pair at 0x1AF0..0x1BE4. */
    s8 catalog[0x134];
    u8 selection;
};

/* Description banner frames and the item description string layout (provisional names). */
#define SHOP_BANNER_NO_ITEM 393
#define SHOP_BANNER_PLAIN 394
#define SHOP_BANNER_CONDITIONAL 395
#define SHOP_ITEM_TEXT_COUNT 55    /* one description per item for each form group */
#define SHOP_ITEM_TEXT_SPECIAL 234 /* form 6 text for item 13 */
#define SHOP_CONSUMABLE_TEXT_BASE 48
#define SHOP_NUMBER_MAX 999

/* Description banner frames and the item description string layout (provisional names). */
#define SHOP_BANNER_NO_ITEM 393
#define SHOP_BANNER_PLAIN 394
#define SHOP_BANNER_CONDITIONAL 395
#define SHOP_ITEM_TEXT_COUNT 55    /* one description per item for each form group */
#define SHOP_ITEM_TEXT_SPECIAL 234 /* form 6 text for item 13 */
#define SHOP_CONSUMABLE_TEXT_BASE 48
#define SHOP_NUMBER_MAX 999
extern const struct SceneValueItemDefinition gItemActionDefinitions[];
extern const struct SceneValueConsumableDefinition gConsumableDefinitions[];
s32 MessageWindow_Clear(void);
u32 ScrollingDialogue_ClearScript(void);
s32 MessageWindow_SetMessageTable(const void *);
s32 MessageWindow_SetBounds(s32, s32, s32, s32);
s32 MessageWindow_SetDisplayMode(s32);
s32 MessageWindow_ShowMessage(s32);
s32 ScrollingDialogue_SetScript(const u8 *);
s32 ScrollingDialogue_SetNumberArgument(s32, s32);
void SceneInputPanel_ShowItemComparison(struct AnimSprite *, struct AnimSprite *,
                                        struct AnimSpriteResource *, const void *, s32);
void SceneInputPanel_ShowAttributeComparison(struct AnimSprite *, struct AnimSprite *,
                                             struct AnimSprite *, struct AnimSpriteResource *,
                                             s32);
struct ShopWidgetFlags {
    u32 flags;
    u8 unknown4[0x5C];
};
struct ShopFlagsView {
    u8 unknown0[0xB0];
    struct ShopWidgetFlags widgets[54];
};
u32 Selection_GetDisplayFrame(s32);
s32 GameState_IsConsumableSlotEquipped(u32);
void SceneHud_SetKeyframePaletteBank(struct AnimSprite *, u32);
#endif
