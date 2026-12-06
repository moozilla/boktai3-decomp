#include "global.h"
// emits three bursts at angle minus spread / angle / angle plus spread with kinds kind kind+2 kind+4

void DirectionBurst_Emit(const void *, u32, u32, u32);

void DirectionBurst_EmitSpreadTriple(const void *origin, s32 angle, s32 spread, u32 kind,
                                     u32 parameter)
{
    s32 i;

    for (i = 0; i < 3; i++)
        DirectionBurst_Emit(origin, (angle - spread + spread * i) & 0xff, kind + i * 2, parameter);
}
