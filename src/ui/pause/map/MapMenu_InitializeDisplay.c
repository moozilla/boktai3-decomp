#include "global.h"
#include "engine/engine.h"
#include "engine/video/render.h"
#include "ui/pause/scene_hud_display.h"

void MapMenu_PositionMarkers(struct SceneHudState *);
u32 GameState_GetMapRevealFlag(u32);
void MapMenu_InitializePageBounds(struct SceneHudState *);
void MapMenu_ClampScrollAndUpdateArrows(struct SceneHudState *);
void MapMenu_RefreshMarkers(struct SceneHudState *);
void MapMenu_DrawActiveMarkers(struct SceneHudState *, s32, s32);
void MapScreen_ClearMapLayer(struct SceneHudState *);
void MapMenu_ResetMarkers(struct SceneHudState *);
s32 MessageWindow_SetMessageTable(const void *);
void MessageWindow_SetPalette(int);
s32 MessageWindow_SetDisplayMode(s32);
void MenuSequence_SelectEntryMessage(struct SceneHudState *);
void MapMenu_UpdateInput(void);
void Hud_SetInteractionCallback(void *, void (*)(void), int);

void MapMenu_InitializeDisplay(struct SceneHudState *p)
{
    u32 fill;
    p->mapLayerMap = (void *)p->resource1C;
    MapMenu_PositionMarkers(p);
    p->navigationPage = p->currentMapPage;
    if (p->navigationPages && GameState_GetMapRevealFlag(p->navigationPages[p->navigationPage].map))
        p->showAllMapLinks = 1;
    else
        p->showAllMapLinks = 0;
    fill = 0;
    Bg_SetupLayers(6, 2, p->mapLayerMap, 0, 0, 1, &fill);
    if (p->showAllMapLinks) {
        s32 dx, dy, tx, ty;
        MapMenu_InitializePageBounds(p);
        p->mapScrollX = p->mapPositionX + p->mapFocusX - 120;
        p->mapScrollY = p->mapPositionY + p->mapFocusY - 80;
        MapMenu_ClampScrollAndUpdateArrows(p);
        MapMenu_RefreshMarkers(p);
        Bg_SetLayerMap(1, p->mapLayerMap, p->navigationPages[p->navigationPage].layerScreen);
        dx = (s16)p->mapScrollX - (s16)p->mapFocusX;
        dy = (s16)p->mapScrollY - (s16)p->mapFocusY;
        tx = dx >> 3;
        ty = (dy >> 3) & ~1;
        BgGfx_LoadTilemapSimple(1, tx, ty, dx, dy);
        MapMenu_DrawActiveMarkers(p, tx, ty);
    } else {
        MapScreen_ClearMapLayer(p);
        MapMenu_ResetMarkers(p);
    }
    MessageWindow_SetMessageTable(p->optionUpperAScript);
    MessageWindow_SetPalette(0xefda);
    MessageWindow_SetDisplayMode(1);
    MenuSequence_SelectEntryMessage(p);
    Hud_SetInteractionCallback(p, MapMenu_UpdateInput, 0);
}
