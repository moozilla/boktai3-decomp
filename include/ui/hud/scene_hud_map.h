#ifndef GUARD_SCENE_HUD_MAP_H
#define GUARD_SCENE_HUD_MAP_H
#include "effects/screen/background_controller.h"

/* Partial tilemap view of the shared 0x30-byte background record. */
extern const u8 gSceneHudMeterStartByCount[];
extern const u16 gSceneHudMeterFilledTiles[], gSceneHudMeterEmptyTiles[];
u16 *SceneHud_GetMapCell(u32, u32, u32);
void SceneHud_FillDigitBacking(u32, u32, s32);
void SceneHud_FillEmptyDigitRow(u32, u32, s32);
void SceneHud_DrawDecimal(s32, s32, u32, u32, s32);
void SceneHud_DrawCenteredMeter(s32);
#endif
