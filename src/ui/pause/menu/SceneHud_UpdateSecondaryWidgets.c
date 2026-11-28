#include "global.h"
#include "ui/pause/scene_hud_display.h"

void PauseMenu_LoadCategoryIconFrame(struct SceneHudState *, struct AnimSprite *, s32);
void PauseMenu_LoadEquipmentIconFrame(struct SceneHudState *, struct AnimSprite *, s32);
s32 PauseMenu_GetEquipmentRowY(struct SceneHudState *, s32, s32, s32, s32);

void SceneHud_UpdateSecondaryWidgets(struct SceneHudState *p)
{
    s32 i;
    for (i = 0; i < 3; i++) {
        s32 index = i + p->selection;
        if (index >= p->secondaryCount)
            index -= p->secondaryCount;
        if (((struct SceneHudSecondaryView *)p)->options[index].enabled)
            PauseMenu_LoadEquipmentIconFrame(
                p, &p->secondaryWidgets[i],
                ((struct SceneHudSecondaryView *)p)->options[index].icon);
        else
            PauseMenu_LoadCategoryIconFrame(
                p, &p->secondaryWidgets[i],
                ((struct SceneHudSecondaryView *)p)->options[index].icon);
        p->secondaryWidgets[i].position.y = PauseMenu_GetEquipmentRowY(p, i, p->selection, 3, 0);
    }
}
