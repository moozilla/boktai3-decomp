#include "global.h"
#include "ui/pause/scene_hud_display.h"

void PauseMenu_LoadAttributeIconFrame(struct SceneHudState *, struct AnimSprite *, s32);
s32 PauseMenu_GetEquipmentRowY(struct SceneHudState *, s32, s32, s32, s32);

void PauseMenu_RefreshEquipmentSlotIcons(struct SceneHudState *p)
{
    s32 i;
    for (i = 0; i < 3; i++) {
        struct SceneHudPrimaryOption *option = &p->primaryOptions[i];
        struct AnimSprite *widget = &p->primaryWidgets[i];
        PauseMenu_LoadAttributeIconFrame(p, widget, option->icon);
        widget->position.y = PauseMenu_GetEquipmentRowY(p, i, p->primarySelection, 3, 0);
    }
}
