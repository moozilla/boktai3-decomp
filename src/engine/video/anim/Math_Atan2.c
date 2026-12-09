#include "global.h"
/* The first octant includes equal components at Q8 ratio 256. */
extern const u8 gAtan2Table[];
s32 Div(s32, s32);
s32 Math_Atan2(s32 x, s32 y)
{
    if (x == 0) {
        if (y == 0)
            return 0;
        if (y > 0)
            return 0x40;
        return 0xC0;
    }
    if (y == 0) {
        if (x > 0)
            return 0;
        return 0x80;
    }
    if (x > 0) {
        if (y > 0) {
            if (x > y)
                return gAtan2Table[Div(y << 8, x)];
            return 0x40 - gAtan2Table[Div(x << 8, y)];
        } else {
            s32 ny = -y;
            if (x > ny)
                return (0x100 - gAtan2Table[Div(-(y << 8), x)]) & 0xFF;
            return gAtan2Table[Div(x << 8, ny)] + 0xC0;
        }
    } else {
        if (y > 0) {
            s32 nx = -x;
            if (nx > y) {
                return 0x80 - gAtan2Table[Div(y << 8, nx)];
            }
            return gAtan2Table[-Div(x << 8, y)] + 0x40;
        } else {
            s32 nx = -x;
            s32 ny = -y;
            if (nx > ny)
                return gAtan2Table[-Div(y << 8, nx)] + 0x80;
            return 0xC0 - gAtan2Table[-Div(x << 8, ny)];
        }
    }
}
