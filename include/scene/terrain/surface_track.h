#ifndef GUARD_SURFACE_TRACK_H
#define GUARD_SURFACE_TRACK_H

#include "global.h"

/* The terrain cell a moving body stands on and the one it stood on before (a scene body's
 * movementProbe points at one; Terrain_MoveFootprint updates it). */
struct SurfaceTrack {
    u8 blocked, unknown1[3];
    u16 previousCell, cell;
    u8 previousHeight, height, previousShape, shape;
    u16 previousFlags, flags;
};

#endif
