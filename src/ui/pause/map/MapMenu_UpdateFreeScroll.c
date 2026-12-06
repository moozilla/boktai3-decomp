#include "global.h"
#include "engine/input.h"
#include "ui/pause/scene_hud_display.h"
// scrolls the map by 2 pixels per d-pad direction then clamps reloads the tilemap redraws location icons and repositions markers

void MapMenu_ClampScrollAndUpdateArrows(struct SceneHudState *);
void MapMenu_DrawLocationIcons(struct SceneHudState *, s32, s32);
void MapScreen_StepDirectionalIndicators(struct SceneHudState *);

void MapMenu_UpdateFreeScroll(struct SceneHudState *p)
{
    s32 moved = 0;

    if (gPadState[0] & 0x20) {
        p->mapScrollX -= 2;
        moved = 1;
    } else if (gPadState[0] & 0x10) {
        p->mapScrollX += 2;
        moved = 1;
    }
    if (gPadState[0] & 0x40) {
        p->mapScrollY -= 2;
        moved = 1;
    } else if (gPadState[0] & 0x80) {
        p->mapScrollY += 2;
        moved = 1;
    }
    if (moved) {
        MapMenu_ClampScrollAndUpdateArrows(p);
        BgGfx_LoadTilemapSimple(1, (s16)p->mapScrollX >> 3, ((s16)p->mapScrollY >> 3) & 0xFFFFFFFE,
                                (s16)p->mapScrollX, (s16)p->mapScrollY);
        MapMenu_DrawLocationIcons(p, (s16)p->mapScrollX >> 3,
                                  ((s16)p->mapScrollY >> 3) & 0xFFFFFFFE);
        p->mapPositionMarkers[0].position.x = p->mapPositionX - p->mapScrollX;
        p->mapPositionMarkers[0].position.y = p->mapPositionY - p->mapScrollY;
        if (!(p->mapPositionMarkers[1].flags & 1)) {
            p->mapPositionMarkers[1].position.x = p->otherMapX - p->mapScrollX;
            p->mapPositionMarkers[1].position.y = p->otherMapY - p->mapScrollY;
        }
    }
    MapScreen_StepDirectionalIndicators(p);
}
