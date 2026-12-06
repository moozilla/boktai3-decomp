#include "global.h"
#include "scene/collision/contact_position.h"
// emits three bursts from points spaced along the x or z axis with angles fanned by 16; near DirectionBurst_EmitStaggeredLine
void DirectionBurst_Emit(const void *, u32, u32, u32);
void DirectionBurst_EmitAxisLine(const struct ContactPosition *origin, s32 direction, s32 spacing,
                                 u32 kind, u32 parameter)
{
    struct ContactPosition position = *origin;
    s16 *coordinate = &position.z;
    s32 i, angle;
    if (direction)
        coordinate = &position.x;
    *coordinate -= spacing;
    switch (direction) {
        case 0:
            for (i = 0; i < 3; i++) {
                DirectionBurst_Emit(&position, (i - 1) * 16, kind, parameter);
                *coordinate += spacing;
            }
            break;
        case 1:
            for (i = 2, angle = 80; i >= 0; i--) {
                DirectionBurst_Emit(&position, angle, kind, parameter);
                *coordinate += spacing;
                angle -= 16;
            }
            break;
    }
}
