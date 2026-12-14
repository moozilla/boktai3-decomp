#include "global.h"
#include "bosses/vanargand/positioned_effect_coordinates.h"
void *BgGfx_LoadMapCached(u16);
void Bg_SetupLayers(int, int, void *, int, int, int, void *);
void Bg_SetPriority(u32, s32);
static inline void SetPosition(struct ContactPosition *v, s16 x, s16 y, s16 z)
{
    v->x = x;
    v->y = y;
    v->z = z;
}
/* Load the body's map (0xA96A) on BG layer 1 and center the backdrop at (512, 256, 512). */
void SceneBackdrop_Initialize(void *unused, struct VanargandBackdrop *p)
{
    s32 layer;
    void *resource = BgGfx_LoadMapCached(0xa96a);
    p->map = resource;
    layer = 1;
    Bg_SetupLayers(1, 0, resource, 0, 0, 1, &layer);
    Bg_SetPriority(2, 2);
    SetPosition(&p->position, 0x200, 0x100, 0x200);
}
