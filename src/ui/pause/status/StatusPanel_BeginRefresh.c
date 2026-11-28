#include "global.h"
#include "engine/ram.h"
#include "ui/pause/scene_hud_display.h"

void SelectionPanel_ClearTileColumns(void);
void SceneHud_ApplySecondarySelection(struct SceneHudState *);
void PauseMenu_ApplySelectedEquipment(struct SceneHudState *);
void SceneHud_RefreshWidgetVisibility(struct SceneHudState *);
void Hud_OnUnpausedRefresh(void);
void Hud_SetUpdateCallback(struct SceneHudState *, void (*)(void));

void StatusPanel_BeginRefresh(void)
{
    struct SceneHudState *p = (void *)gFieldHud;

    if (p) {
        struct SceneHudControlAnimation *box;

        SelectionPanel_ClearTileColumns();
        box = &p->controlAnimation;
        box->flags |= 1;
        SceneHud_ApplySecondarySelection(p);
        PauseMenu_ApplySelectedEquipment(p);
        SceneHud_RefreshWidgetVisibility(p);
        Hud_SetUpdateCallback(p, Hud_OnUnpausedRefresh);
    }
}
