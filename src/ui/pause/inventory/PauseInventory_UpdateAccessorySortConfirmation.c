#include "global.h"
#include "ui/pause/scene_hud_display.h"
s32 PauseMenu_UpdateBinaryChoice(void *);
void GameState_SortAccessorySlots(s32);
void PauseInventory_ReturnToAccessoryActions(void *);
void PauseInventory_UpdateAccessorySortConfirmation(struct SceneHudState *p)
{
    s32 r = PauseMenu_UpdateBinaryChoice(p);
    if (r == 0) {
        Sound_PlaySong(0xde);
        PauseInventory_ReturnToAccessoryActions(p);
    } else if (r == 1) {
        Sound_PlaySong(0xdd);
        GameState_SortAccessorySlots(0);
        p->actionGridGroup = 0;
        p->unknown4389 = 0;
        p->actionSelection = 0;
        PauseInventory_ReturnToAccessoryActions(p);
    }
}
