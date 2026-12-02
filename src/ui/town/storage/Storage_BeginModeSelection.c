#include "global.h"
#include "ui/widgets/scene_input_navigation.h"
#include "ui/town/storage_screen.h"
void Storage_SetCategoryPalette(struct StorageScreen *, u16 *);
void Storage_SetState(struct StorageScreen *,
                             void (*)(struct StorageScreen *), u32);
void Storage_HideItemDetails(struct StorageScreen *);
void Storage_InitSelectionGrid(void *, u32, u32, u32, u32);
void Storage_InitSlotMapping(struct StorageScreen *, s32);
void Storage_UpdateCursorPosition(void *, void *);
void Storage_RefreshCategoryWidgets(struct StorageScreen *);
void Storage_UpdateModeSelection(struct StorageScreen *);
void Storage_BeginModeSelection(struct StorageScreen *p, s32 mode)
{
    Storage_InitSlotMapping(p, (p->categoryKinds[p->category] & 1) << 4);
    Storage_HideItemDetails(p);
    switch (mode) {
        case 1:
            Storage_InitSelectionGrid(&p->gridKind, 0, 8, 1, 3);
            break;
        case 3:
            Storage_InitSelectionGrid(&p->gridKind, 0, 8, 2, 3);
            break;
        case 2:
            Storage_InitSelectionGrid(&p->gridKind, 0, 8, 3, 3);
            break;
    }
    Storage_UpdateCursorPosition(&p->gridKind, &p->labels[1]);
    Storage_SetState(p, Storage_UpdateModeSelection, 1);
    Storage_SetCategoryPalette(p, p->cursorPalette);
    Storage_RefreshCategoryWidgets(p);
}
