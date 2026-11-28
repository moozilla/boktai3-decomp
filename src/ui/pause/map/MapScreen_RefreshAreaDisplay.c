#include "global.h"
#include "engine/engine.h"
#include "engine/video/render.h"
#include "ui/pause/scene_hud_display.h"

void MapMenu_InitializePageBounds(struct SceneHudState *);
void MapMenu_RefreshNavigationArrows(struct SceneHudState *);
void MapScreen_HideDirectionalIndicators(struct SceneHudState *);
void MapScreen_ClearMapLayer(struct SceneHudState *);

void MapScreen_RefreshAreaDisplay(struct SceneHudState *p)
{
    if (p->showAllMapLinks == 1) {
        Bg_SetLayerMap(1, p->mapLayerMap, p->navigationPages[p->navigationPage].layerScreen);
        MapMenu_InitializePageBounds(p);
        MapMenu_RefreshNavigationArrows(p);
    } else {
        MapScreen_ClearMapLayer(p);
        MapScreen_HideDirectionalIndicators(p);
        MapMenu_RefreshNavigationArrows(p);
    }
}
