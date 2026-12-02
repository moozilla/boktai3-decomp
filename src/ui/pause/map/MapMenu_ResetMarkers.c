#include "global.h"
#include "ui/pause/scene_hud_display.h"

s32 Anim_LoadKeyframe(void *, void *, u32, u32);
void MapMenu_RefreshNavigationArrows(struct SceneHudState *);
u32 MapScreen_GetPositionMarkerKeyframe(struct SceneHudState *);

void MapMenu_ResetMarkers(struct SceneHudState *p)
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
    Anim_LoadKeyframe(&p->mapPositionMarkers[0], &p->widgetResource[1], 3, 1);
    p->mapPositionMarkers[0].position.x = 0;
    p->mapPositionMarkers[0].position.y = 0;
    p->mapPositionMarkers[0].position.z = 0;
    p->mapPositionMarkers[1].flags |= 1;
}
