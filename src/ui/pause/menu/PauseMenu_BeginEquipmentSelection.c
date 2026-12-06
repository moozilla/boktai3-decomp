#include "global.h"
#include "engine/video/render.h"
#include "engine/word_flags.h"
#include "ui/pause/scene_hud_display.h"
void Hud_LoadConditionalPaletteRows(struct SceneHudState *);
void SceneHud_RefreshOptionIcons(struct SceneHudState *);
void Sound_SuspendPlayer29And30Songs(void);
void Hud_SetUpdateCallback(struct SceneHudState *, void *);
void PauseMenu_UpdateEquipmentSelection(void);
void PauseMenu_BeginEquipmentSelection(struct SceneHudState *p)
{
    Hud_LoadConditionalPaletteRows(p);
    SceneHud_RefreshOptionIcons(p);
    Sound_SuspendPlayer29And30Songs();
    WordFlags_Set(4, &gEnginePauseFlags);
    Hud_SetUpdateCallback(p, PauseMenu_UpdateEquipmentSelection);
}
