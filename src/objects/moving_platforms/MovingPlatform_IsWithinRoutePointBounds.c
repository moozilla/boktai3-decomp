#include "objects/moving_platforms/named_object.h"

u32 MovingPlatform_IsWithinRoutePointBounds(struct SceneActorRouteCursor *cursor,
                                            const struct ContactPosition *position, u32 xBound,
                                            u32 zBound)
{
    s32 px = (u16)cursor->point->x, bx = position->x;
    s32 pz = (u16)cursor->point->z, bz = position->z;
    s32 dz = pz - bz;
    s32 dx = px - bx;

    if (dx < 0)
        dx = -dx;
    if (dx <= xBound) {
        if (dz < 0)
            dz = -dz;
        if (dz <= zBound)
            return 1;
    }
    return 0;
}
