#include "global.h"
#include "ui/pause/scene_hud_display.h"
#include "system/game_state/game_state.h"

void PauseMenu_CloseTextWindows(struct SceneHudState *);
void MessageWindow_Clear(void);
void ScrollingDialogue_ClearScript(void);
void ScrollingDialogue_HideImmediately(void);
void MessageWindow_SetBounds(u32, u32, u32, u32);
void PauseMenu_HideAllSprites(struct SceneHudState *);
void PauseMenu_SetPromptIconPositions(struct SceneHudState *, u32, u32);
void PauseMenu_SetPairedIcons(struct SceneHudState *, u32, s32);
void Hud_SetupBackgroundLayer(struct SceneHudState *, u32, u32, u32, u32);
void MapMenu_InitializeDisplay(struct SceneHudState *);
void MenuDisplay_SetPaletteOverrides(struct SceneHudState *, u32, u32, u32, u32);

extern const struct SceneHudNavigationPage *const gMapAreaNavigationPages[];
extern const struct MapFloorLocation *const gMapAreaFloorLocations[];
extern struct MapMenuMarker *const gMapAreaMarkers[];

void MapScreen_InitAreaView(struct SceneHudState *p)
{
    PauseMenu_CloseTextWindows(p);
    MessageWindow_Clear();
    ScrollingDialogue_ClearScript();
    ScrollingDialogue_HideImmediately();
    MessageWindow_SetBounds(0, 0x12, 0x1E, 2);
    p->navigationPages = gMapAreaNavigationPages[(s16)gGameState->savedX];
    p->floorLocations = gMapAreaFloorLocations[(s16)gGameState->savedX];
    p->mapMarkers = gMapAreaMarkers[(s16)gGameState->savedX];
    PauseMenu_HideAllSprites(p);
    AnimSprite_Show(&p->categoryWidgets[0]);
    Anim_LoadKeyframe(&p->categoryWidgets[0], p->widgetResource, 0x51, 0);
    PauseMenu_SetPromptIconPositions(p, 0, 0x18);
    PauseMenu_SetPairedIcons(p, 1, -1);
    Hud_SetupBackgroundLayer(p, p->panelResource, 0, 5, p->config30);
    MapMenu_InitializeDisplay(p);
    MenuDisplay_SetPaletteOverrides(p, 0, 0, 0, 0);
}
