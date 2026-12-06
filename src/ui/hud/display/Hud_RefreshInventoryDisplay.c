#include "global.h"
#include "engine/ram.h"
#include "ui/pause/scene_hud_display.h"
void SceneHud_RebuildSecondaryOptions(struct SceneHudState *);
void SceneHud_UpdateSecondaryWidgets(struct SceneHudState *);
void SceneHud_RefreshWidgetVisibility(struct SceneHudState *);
void Hud_RefreshInventoryDisplay(void)
{
    if (gFieldHud && gFieldHud->actionOwner) {
        SceneHud_RebuildSecondaryOptions(gFieldHud);
        SceneHud_UpdateSecondaryWidgets(gFieldHud);
        if (gFieldHud->controlMode <= 2)
            SceneHud_RefreshWidgetVisibility(gFieldHud);
    }
}
