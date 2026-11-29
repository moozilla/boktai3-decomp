#include "global.h"
#include "engine/ram.h"
#include "ui/pause/scene_hud_display.h"
void SceneHud_RebuildPrimaryOptions(struct SceneHudState *);
void PauseMenu_RefreshEquipmentSlotIcons(struct SceneHudState *);
void SceneHud_RefreshWidgetVisibility(struct SceneHudState *);
void Hud_RefreshEquipmentDisplay(void)
{
    if (gFieldHud && gFieldHud->actionOwner) {
        SceneHud_RebuildPrimaryOptions(gFieldHud);
        PauseMenu_RefreshEquipmentSlotIcons(gFieldHud);
        if (gFieldHud->controlMode <= 2)
            SceneHud_RefreshWidgetVisibility(gFieldHud);
    }
}
