#include "global.h"
// emits count bursts of kind 12 spaced by step and centered on the given angle
void DirectionBurst_Emit(const void *origin, u32 angle, u32 kind, u32 parameter);
void DirectionBurst_EmitCenteredFan(const void *origin, s32 angle, s32 count, s32 step)
{
    s32 i;
    angle = (angle - ((count - 1) * step >> 1)) & 0xff;
    for (i = 0; i < count; i++) {
        DirectionBurst_Emit(origin, (i * step + angle) & 0xff, 12, i + 128);
    }
}
