#include "global.h"
#include "ui/pause/scene_hud_display.h"
int PauseMenu_UpdateBinaryChoice(void *);
void SceneHud_ReturnToActionGrid(void *);
void Inventory_SortConsumables(int);
void Inventory_SortValuables(int);
void PauseMenu_OnSortConfirmationUpdate(struct SceneHudState *p)
{
    int r = PauseMenu_UpdateBinaryChoice(p);
    if (r == 0) {
        Sound_PlaySong(0xde);
        SceneHud_ReturnToActionGrid(p);
    } else if (r == 1) {
        Sound_PlaySong(0xdd);
        if (!p->actionCategory)
            Inventory_SortConsumables(0);
        else
            Inventory_SortValuables(0);
        p->actionGridGroup = 0;
        p->unknown4389 = 0;
        p->actionSelection = 0;
        SceneHud_ReturnToActionGrid(p);
    }
}
