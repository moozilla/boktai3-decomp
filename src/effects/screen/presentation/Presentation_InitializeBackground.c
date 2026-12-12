#include "global.h"
#include "gba/io_reg.h"
#include "engine/video/background_layers.h"
#include "engine/video/background_tilemap.h"

void Bg_ClearTilemap(u32);
void *ScriptProc_Start(u16, u16);
void Bg_SetupLayers(s32, u16, struct BgMapResource *, u16, u16, s32, s32 *);
void Bg_SetLayerMap(s32, struct BgMapResource *, s32);

void Presentation_InitializeBackground(void)
{
    u32 id = 0xA597, pal = 0x81B;
    u32 one;
    s32 mapIndex;
    struct BgMapResource *map;
    u16 *src;
    s32 i, j;

    Bg_ClearTilemap(0);
    Bg_ClearTilemap(2);
    BgGfx_LoadTilemapSimple(2, 0, 0, 0, 0);
    Bg_ClearTilemap(3);
    BgGfx_LoadTilemapSimple(3, 0, 0, 0, 0);
    one = 1;
    {
        u16 *display = &gDispCntShadow;
        u32 control = ~DISPCNT_MODE_1;
        control &= *display;
        control &= ~DISPCNT_MODE_2;
        *display = control;
    }
    map = ScriptProc_Start(0xC091, id);
    mapIndex = 0;
    Bg_SetupLayers(0, 0, map, 0, 0, one, &mapIndex);
    Bg_SetLayerMap(0, map, 4);
    BgGfx_LoadTilemapSimple(0, 0, 0, 0, 0);
    src = (u16 *)((u8 *)ScriptProc_Start(0x92B3, pal) + 0x1B4);
    for (i = 13; i < 16; i++) {
        for (j = 0; j < 16; j++)
            *(gBgPaletteBuffer + i * 16 + j) = *src++;
    }
}
