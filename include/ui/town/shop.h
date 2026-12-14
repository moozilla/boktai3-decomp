#ifndef GUARD_UI_TOWN_SHOP_H
#define GUARD_UI_TOWN_SHOP_H
#include "ui/widgets/scene_input_panel.h"
#include "ui/widgets/scene_input_navigation.h"

/* The shop screen (weapon, item and accessory shops, the traveling merchant and the
 * Gari-Gari-kun stall): one task of 0x1D24 bytes (Shop_Create*). The layout below is the union
 * of every reader in src/ui/town/shop; the checks after it hold it to the
 * task size.
 * Unmeasured names are marked (guess). */

struct Shop;

/* A controller state (Shop.callback) or follow-up step (Shop.action); returns nonzero when
 * the shop closes. */
typedef s32 (*ShopCallback)();

/* Shop.mode, the mode menu's entries (the icon column right of the bag); the menu lists them
 * 4, 1, 3, 2 top to bottom (sModeOrder in Shop_TickModeMenu) and Shop_InitializeController
 * starts on 4. Measured in the item shop (bank save 0017): each entry's prompt and result. */
enum ShopMode {
    SHOP_MODE_NONE,
    SHOP_MODE_REARRANGE = 1, /* arrows icon, "A: swap": move items between bag cells */
    SHOP_MODE_DISCARD = 2,   /* trash icon: "Throw this away?" */
    SHOP_MODE_SORT = 3,      /* grid icon, "A: sort": "Sort the bag?" then Inventory_Sort* */
    SHOP_MODE_TRADE = 4,     /* coin icon: buy from the catalog (blue price), sell from the bag
                                (orange price, "Sell this?") */
};

/* Shop.interactionFlags (read by Shop_UpdateDisplay; provisional names). */
#define SHOP_UI_PAGING      0x01 /* shoulder buttons turn catalog pages */
#define SHOP_UI_CLOCK       0x02 /* Select is held for the clock page */
#define SHOP_UI_CURSOR      0x04
#define SHOP_UI_CATEGORY    0x08 /* show the marker on the source slot */
#define SHOP_UI_VALUE       0x10 /* show the price digits */
#define SHOP_UI_DESCRIPTION 0x20
#define SHOP_UI_REDRAW_GRID 0x40
#define SHOP_UI_REDRAW_INFO 0x80

/* Catalog pages hold eight entries (a 4x2 grid, "GOODS LIST n"); room for seven pages. Measured:
 * San Miguel's item shop (0017) has pageCount 2, page 1 = seven ids and one -1. */
#define SHOP_CATALOG_PAGE_SIZE 8
#define SHOP_CATALOG_PAGES     7

struct Shop {
    struct SceneInputPanel display;       /* 0x0000 grids, cursors, banners, digits */
    const void *messageText;              /* 0x1A88 message table ('m') */
    const void *equipmentText;            /* 0x1A8C equipment descriptions */
    u32 equipmentLabel;                   /* 0x1A90 the equipment catalog's label text */
    const void *itemText, *accessoryText; /* 0x1A94 */
    u8 suffixText[8];                     /* 0x1A9C description suffix (guess) */
    u8 interactionFlags;                  /* 0x1AA4 SHOP_UI_* */
    u8 modeIndex;                         /* 0x1AA5 cursor in the mode menu, 0-3 */
    u8 mode;                              /* 0x1AA6 enum ShopMode */
    u8 catalogMode;                       /* 0x1AA7 */
    u8 category;                          /* 0x1AA8 */
    u8 unknown1AA9;
    u8 choiceSelection;                /* 0x1AAA yes/no cursor (SceneInput_TickChoice) */
    u8 clockMode;                      /* 0x1AAB */
    u8 purchased, sold;                /* 0x1AAC passed to the completion script */
    u8 blinkFrame;                     /* 0x1AAE */
    u8 choiceBlink;                    /* 0x1AAF */
    u8 page, pageCount, itemPageCount; /* 0x1AB0 */
    s8 catalog[SHOP_CATALOG_PAGES * SHOP_CATALOG_PAGE_SIZE]; /* 0x1AB3 ids, -1 for none */
    s16 destination;                       /* 0x1AEC slot an action goes to, -1 for none */
    u16 frame;                             /* 0x1AEE frames in the current state */
    struct SceneInputPair transition;      /* 0x1AF0 the two sprites that fly on a move */
    struct SceneInputGrid grid;            /* 0x1BE4 cursor over inventory and catalog */
    struct SceneInputGlyphPair modeGlyphs; /* 0x1C14 */
    u32 completionScript;                  /* 0x1CF4 */
    ShopCallback action;                   /* 0x1CF8 */
    ShopCallback callback;                 /* 0x1CFC */
    struct SceneInputHighlight highlight;  /* 0x1D00 */
};
typedef char ShopSizeCheck[sizeof(struct Shop) == 0x1D24 ? 1 : -1];
typedef char ShopDestinationCheck[(u32) & ((struct Shop *)0)->destination == 0x1AEC ? 1 : -1];
typedef char ShopGridCheck[(u32) & ((struct Shop *)0)->grid == 0x1BE4 ? 1 : -1];

#endif
