#include "global.h"
#include "engine/video/render.h"
#include "scene/motion/scene_actor_chase_shared.h"
#include "ui/pause/scene_hud_display.h"
void SelectionPanel_ClearTileColumns(struct SceneHudState *);
void SceneHud_ApplySecondarySelection(struct SceneHudState *);
void PauseMenu_ApplySelectedEquipment(struct SceneHudState *);
void PauseMenu_ApplySelectedVariant(struct SceneHudState *);
void SceneHud_RefreshWidgetVisibility(struct SceneHudState *);
void Sound_RestartPlayer29And30Songs(void);
void Hud_SetUpdateCallback(struct SceneHudState *, void *);
void Hud_UpdateEquipmentPrompt(void);
void PauseMenu_FinishEquipmentSelection(struct SceneHudState *p)
{
    SelectionPanel_ClearTileColumns(p);
    SceneHud_ApplySecondarySelection(p);
    PauseMenu_ApplySelectedEquipment(p);
    PauseMenu_ApplySelectedVariant(p);
    p->primaryBlinkTimer = 0;
    SceneHud_RefreshWidgetVisibility(p);
    Sound_RestartPlayer29And30Songs();
    SceneActorChase_AndWordFlags(&gEnginePauseFlags, ~4);
    Hud_SetUpdateCallback(p, Hud_UpdateEquipmentPrompt);
}
