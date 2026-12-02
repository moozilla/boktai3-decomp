#include "global.h"
#include "ui/pause/scene_hud_display.h"

s32 Anim_LoadKeyframe(void *, void *, u32, u32);
void MapMenu_RefreshNavigationArrows(struct SceneHudState *);
u32 MapScreen_GetPositionMarkerKeyframe(struct SceneHudState *);

void MapMenu_RefreshMarkers(struct SceneHudState *p)
{
    MapMenu_RefreshNavigationArrows(p);
    if (p->navigationDestinations[0] != -1 ||
        p->navigationDestinations[1] != -1 ||
        p->navigationDestinations[2] != -1 ||
        p->navigationDestinations[3] != -1) {
        Anim_LoadKeyframe(&p->motionWidgets[2], p->widgetResource, 0x72, 1);
        p->motionWidgets[2].flags &= ~1;
        p->motionWidgets[2].position.x = 0;
        p->motionWidgets[2].position.y = 0;
        p->motionWidgets[2].position.z = 0;
    }
    p->mapPositionMarkers[0].flags &= ~1;
    Anim_LoadKeyframe(&p->mapPositionMarkers[0], &p->widgetResource[1],
                      (u16)MapScreen_GetPositionMarkerKeyframe(p), 1);
    p->mapPositionMarkers[0].position.x = p->mapPositionX - (p->mapScrollX - p->mapFocusX);
    p->mapPositionMarkers[0].position.y = p->mapPositionY - (p->mapScrollY - p->mapFocusY);
    p->mapPositionMarkers[0].position.z = 0;
    if (p->otherMapPage == p->currentMapPage) {
        p->mapPositionMarkers[1].flags &= ~1;
        p->mapPositionMarkers[1].position.x = p->otherMapX - (p->mapScrollX - p->mapFocusX);
        p->mapPositionMarkers[1].position.y = p->otherMapY - (p->mapScrollY - p->mapFocusY);
        p->mapPositionMarkers[1].position.z = 0;
    }
}
