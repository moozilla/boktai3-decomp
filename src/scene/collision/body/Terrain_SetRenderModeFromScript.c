#include "global.h"
#include "engine/video/render.h"
struct Grid {
    u8 pad0[8];
    s16 originX, originY; /* BG map pixels * 16 */
};
struct TerrainTask {
    u32 unk0;
    struct Grid *grid;
};
s32 Script_GetKeywordValue(u32, u32);
struct TerrainTask *ResourceRegistry_GetResource(u32);
void Video_SetRenderCallbacks(u32, void (*)(void), void (*)(void), void (*)(void));
void SpriteOam_QueueProjectedSprites(void);
void Sprite_RenderScaledList(void);
void sub_08219624(void);
void SpriteOam_QueueCameraRelativeSprites(void);
void Sprite_RenderCameraRelativeList(void);
void sub_0821964C(void);
void Terrain_SetRenderModeFromScript(void)
{
    s32 mode = Script_GetKeywordValue('v', 0);
    struct TerrainTask *terrain;
    if (mode == 0) {
        terrain = ResourceRegistry_GetResource(0x56C2);
        Video_SetRenderCallbacks(0, SpriteOam_QueueProjectedSprites, Sprite_RenderScaledList,
                                 sub_08219624);
        if (terrain && terrain->grid) {
            gCamera.offsetX = terrain->grid->originX >> 4;
            gCamera.offsetY = terrain->grid->originY >> 4;
            return;
        }
    } else {
        Video_SetRenderCallbacks(mode, SpriteOam_QueueCameraRelativeSprites,
                                 Sprite_RenderCameraRelativeList, sub_0821964C);
    }
    gCamera.offsetX = 0;
    gCamera.offsetY = 0;
}
