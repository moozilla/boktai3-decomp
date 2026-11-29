#include "global.h"
#include "ui/pause/scene_hud_display.h"

void SceneHud_RebuildTertiaryOptions(struct SceneHudState *);
void SceneHud_UpdateTertiaryWidgets(struct SceneHudState *);
void SceneHud_RefreshWidgetVisibility(struct SceneHudState *);
void PauseMenu_ApplySelectedVariant(struct SceneHudState *);

void SelectionPanel_ResetSecondarySelection(struct SceneHudState *p)
{
    p->tertiarySelection = 0;
    SceneHud_RebuildTertiaryOptions(p);
    SceneHud_UpdateTertiaryWidgets(p);
    SceneHud_RefreshWidgetVisibility(p);
    PauseMenu_ApplySelectedVariant(p);
}
