#include "global.h"
s32 Div(s32, s32);
s32 CameraFollow_ConvertDistanceScale(u32 unused, s32 distance)
{
    return Div(distance, 0x100);
}
