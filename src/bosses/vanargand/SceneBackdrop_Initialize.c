#include "global.h"
struct SceneBackdrop {
    void *resource;
    u32 unknown4;
    s16 values[3];
};
void *BgGfx_LoadMapCached(u16);
void Bg_SetupLayers(int, int, void *, int, int, int, void *);
void Bg_SetPriority(u32, s32);
static inline void SetValues(s16 *v, s16 x, s16 y, s16 z)
{
    v[0] = x;
    v[1] = y;
    v[2] = z;
}
void SceneBackdrop_Initialize(void *unused, struct SceneBackdrop *p)
{
    s32 layer;
    void *resource = BgGfx_LoadMapCached(0xa96a);
    p->resource = resource;
    layer = 1;
    Bg_SetupLayers(1, 0, resource, 0, 0, 1, &layer);
    Bg_SetPriority(2, 2);
    SetValues(p->values, 0x200, 0x100, 0x200);
}
