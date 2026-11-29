#include "effects/screen/orbit_background.h"
#include "engine/video/render.h"
#include "bosses/vanargand/vanargand_parts.h"
static inline s32 scale(s32 value, u32 shift)
{
    if (value >= 0)
        return value >> shift;
    return -(-value >> shift);
}
s32 OrbitBackground_Tick(struct OrbitBackground *background)
{
    struct ContactPosition screen;
    OrbitBackground_UpdateVisibility(background);
    if (background->enabled) {
        s32 x, y, scrollX, scrollY;
        OrbitBackground_UpdatePosition(background);
        Vanargand_Project(&screen, &background->position);
        x = (s16)gCameraOrigin[0] - screen.x;
        scrollX = x + 128;
        y = (s16)gCameraOrigin[1] - screen.y;
        scrollY = y + 128;
        BgGfx_LoadTilemapSimple(1, scale(x, 3), scale(scrollY - 128, 3) & ~1, scrollX - 120,
                                scrollY - 80);
    }
    return 0;
}
