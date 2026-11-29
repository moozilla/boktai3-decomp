#include "global.h"

void DirectionBurst_Emit(const void *, u32, u32, u32);

void sub_0819F49C(const void *origin, s32 angle, s32 spread, u32 kind, u32 parameter)
{
    s32 i;

    for (i = 0; i < 3; i++)
        DirectionBurst_Emit(origin, (angle - spread + spread * i) & 0xff, kind + i * 2, parameter);
}
