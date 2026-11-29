#include "global.h"

u32 Math_Atan2(s32, s32);

u32 Hresvelgr_GetHomingShotTargetAngle(u8 *p, u8 *q)
{
    return Math_Atan2(*(s16 *)q - *(s16 *)(p + 0x1C), *(s16 *)(q + 4) - *(s16 *)(p + 0x20));
}
