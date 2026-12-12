#ifndef GUARD_NAV_STEERING_H
#define GUARD_NAV_STEERING_H

#include "scene/terrain/nav_mesh.h"

void NavMesh_UpdateProbe(struct NavMeshRoute *route, struct ContactPosition *target);
s32 Math_Atan2(s32, s32);
s32 Actor_MoveAlongAngle(struct ContactPosition *pos, u32 angle, s32 dist);

static inline void NavSteering_Subtract(struct ContactPosition *out, struct ContactPosition *a,
                                        struct ContactPosition *b)
{
    out->x = a->x - b->x;
    out->y = a->y - b->y;
    out->z = a->z - b->z;
}

#endif
