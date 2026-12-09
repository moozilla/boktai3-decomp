#ifndef GUARD_MOVING_PLATFORM_BOUNDS_H
#define GUARD_MOVING_PLATFORM_BOUNDS_H
#include "engine/math/scene_vec.h"

/* Half extents (x, y, z) around a moving platform, the moving platform file's
 * .data (086064B4). */
extern struct SceneVec gMovingPlatformContactBounds; /* the player touches the platform */
extern struct SceneVec gMovingPlatformAttachBounds;  /* the player rides it */
extern struct SceneVec gMovingPlatformTetherBounds;  /* a tethered platform is clamped to */

#endif
