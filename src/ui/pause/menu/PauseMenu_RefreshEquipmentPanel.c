#include "global.h"
#include "ui/pause/scene_hud_display.h"

void sub_08168850(struct SceneHudState *);
void SceneHud_UpdateSecondaryWidgets(struct SceneHudState *);
void SceneHud_RefreshWidgetVisibility(struct SceneHudState *);
void SceneHud_ApplySecondarySelection(struct SceneHudState *);

void PauseMenu_RefreshEquipmentPanel(struct SceneHudState *p)
{
    sub_08168850(p);
    SceneHud_UpdateSecondaryWidgets(p);
    SceneHud_RefreshWidgetVisibility(p);
    SceneHud_ApplySecondarySelection(p);
}
