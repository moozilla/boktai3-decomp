#include "global.h"
#include "ui/pause/scene_hud_display.h"
s32 PauseMenu_UpdateBinaryChoice(void *);
void Inventory_SortEquipment(s32);
void SceneHud_BeginEquipmentSelection(void *);
void Hud_UpdateInventorySortConfirmation(struct SceneHudState *p)
{
    s32 r = PauseMenu_UpdateBinaryChoice(p);
    if (r == 0) {
        Sound_PlaySong(0xde);
        SceneHud_BeginEquipmentSelection(p);
    } else if (r == 1) {
        Sound_PlaySong(0xdd);
        Inventory_SortEquipment(0);
        p->actionGridGroup = 0;
        p->unknown4389 = 0;
        p->actionSelection = 0;
        SceneHud_BeginEquipmentSelection(p);
    }
}
