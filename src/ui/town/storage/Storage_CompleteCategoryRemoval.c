#include "global.h"
#include "ui/widgets/scene_input_grid.h"
#include "ui/town/storage_screen.h"
#include "system/game_state/game_state.h"
void Inventory_ClearItemSlot(u32);
void Inventory_RemoveEquipmentEntry(s32);
void Sound_PlaySong(u32);
void Storage_UpdateBrowseIntro(struct StorageScreen *);
void Storage_SetState(struct StorageScreen *, void (*)(struct StorageScreen *), u32);
void Storage_CompleteCategoryRemoval(struct StorageScreen *p)
{
    if (SceneInput_TickPairTransition(&p->markers)) {
        switch (p->categoryKinds[p->category] >> 1) {
            case 0:
                Inventory_ClearItemSlot(p->slots[p->savedSelection]);
                break;
            case 1:
                Inventory_RemoveEquipmentEntry(p->slots[p->savedSelection]);
                break;
            case 2:
                *(p->slots[p->savedSelection] + gGameState->itemStorage.table160) = -1;
                break;
        }
        Sound_PlaySong(0x10E);
        Storage_SetState(p, Storage_UpdateBrowseIntro, 0);
    }
}
