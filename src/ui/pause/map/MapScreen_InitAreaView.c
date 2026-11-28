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

extern const struct SceneHudNavigationPage *const gUnk_08611BA8[];
extern const struct MapFloorLocation *const gUnk_08611BC0[];
extern struct MapMenuMarker *const gUnk_08611BD8[];

void MapScreen_InitAreaView(struct SceneHudState *p)
{
    struct AnimSprite *icon;

    PauseMenu_CloseTextWindows(p);
    MessageWindow_Clear();
    ScrollingDialogue_ClearScript();
    ScrollingDialogue_HideImmediately();
    MessageWindow_SetBounds(0, 0x12, 0x1E, 2);
    p->navigationPages = (struct SceneHudNavigationPage *)gUnk_08611BA8[(s16)gGameState->savedX];
    p->floorLocations = gUnk_08611BC0[(s16)gGameState->savedX];
    p->mapMarkers = gUnk_08611BD8[(s16)gGameState->savedX];
    PauseMenu_HideAllSprites(p);
    icon = &p->categoryWidgets[0];
    icon->flags &= ~1;
    Anim_LoadKeyframe(icon, p->widgetResource, 0x51, 0);
    PauseMenu_SetPromptIconPositions(p, 0, 0x18);
    PauseMenu_SetPairedIcons(p, 1, -1);
    Hud_SetupBackgroundLayer(p, p->panelResource, 0, 5, p->config30);
    MapMenu_InitializeDisplay(p);
    MenuDisplay_SetPaletteOverrides(p, 0, 0, 0, 0);
}
