#ifndef GUARD_TILEMAP_PANEL_H
#define GUARD_TILEMAP_PANEL_H
#include "engine/engine.h"
#include "scene/camera/scene_camera.h"

void TilemapPanel_DrawRegion(struct TilemapPanel *, s32, s32, s32, s32, s32, s32, s32, s32, s32,
                             s32);
void TilemapPanel_StreamColumns(struct TilemapPanel *);
#endif
