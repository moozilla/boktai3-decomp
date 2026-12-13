#ifndef GUARD_SCENE_CAMERA_H
#define GUARD_SCENE_CAMERA_H
#include "engine/task.h"

/* TilemapPanel_Initialize publishes this task. Projection uses its scrolling
 * origin, independent of the render camera and its bounds task. */
struct TilemapScrollSource {
    s32 x;
    s32 y; /* unused by the coffin bike writer */
    s32 z;
    s32 unused;
};
struct TilemapScroll {
    s32 x, y, previousX, previousY, width, height;
};
struct TilemapPanel {
    struct Task task;
    struct TilemapScrollSource *scrollSource;
    const u16 *tileData;
    u8 *mapScript;
    u8 *map;
    s32 mapSize; /* Number of map columns. Also used by the HUD to scale its progress meter. */
    u8 *tileListScript;
    u16 *tiles;
    s32 tileCount;
    s32 nextPreviewTile;
    s32 atEnd, drawnX;
    struct TilemapScroll scroll;
    u16 *screenMap;
};

/* 0x020004B8 */
extern struct TilemapPanel *gSceneCamera;

#endif
