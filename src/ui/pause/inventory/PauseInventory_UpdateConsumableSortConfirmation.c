#include "global.h"
#include "ui/pause/scene_hud_display.h"
s32 PauseMenu_UpdateBinaryChoice(void *);
void GameState_SortConsumableSlots(s32);
void PauseInventory_ReturnToConsumableActions(void *);
void PauseInventory_UpdateConsumableSortConfirmation(struct SceneHudState *p)
{
    s32 r = PauseMenu_UpdateBinaryChoice(p);
    if (r == 0) {
        Sound_PlaySong(0xde);
        PauseInventory_ReturnToConsumableActions(p);
    } else if (r == 1) {
        Sound_PlaySong(0xdd);
        GameState_SortConsumableSlots(0);
        p->actionGridGroup = 0;
        p->unknown4389 = 0;
        p->actionSelection = 0;
        PauseInventory_ReturnToConsumableActions(p);
    }
}
