#include "global.h"
#include "ui/pause/scene_hud_display.h"

void SceneHud_RebuildSecondaryOptions(struct SceneHudState *);
void SceneHud_UpdateSecondaryWidgets(struct SceneHudState *);
void SceneHud_RefreshWidgetVisibility(struct SceneHudState *);
void SceneHud_ApplySecondarySelection(struct SceneHudState *);

void PauseMenu_RefreshEquipmentPanel(struct SceneHudState *p)
{
    SceneHud_RebuildSecondaryOptions(p);
    SceneHud_UpdateSecondaryWidgets(p);
    SceneHud_RefreshWidgetVisibility(p);
    SceneHud_ApplySecondarySelection(p);
}
