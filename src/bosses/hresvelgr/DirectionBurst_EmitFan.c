#include "global.h"
// emits count bursts of the given kind starting at angle and spaced by step
void DirectionBurst_Emit(const void *origin, u32 angle, u32 kind, u32 parameter);
void DirectionBurst_EmitFan(const void *origin, s32 angle, s32 count, s32 step, s32 kind)
{
    s32 i;
    for (i = 0; i < count; i++) {
        DirectionBurst_Emit(origin, (angle + i * step) & 0xff, kind, 128);
    }
}
