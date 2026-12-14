#include "global.h"
#include "scene/collision/contact_position.h"
#include "bosses/hresvelgr/hresvelgr_travel.h"
static inline void SceneMover_SubtractVector(struct ContactPosition *out,
                                             const struct ContactPosition *a,
                                             const struct ContactPosition *b)
{
    out->x = a->x - b->x;
    out->y = a->y - b->y;
    out->z = a->z - b->z;
}
s32 Hresvelgr_IsNearTarget(struct HresvelgrTravelActor *p, s32 threshold)
{
    struct ContactPosition difference;
    s32 distance;
    SceneMover_SubtractVector(&difference, &p->target, &p->base.body.position);
    distance = (difference.x * difference.x) + (difference.z * difference.z);
    if (distance <= threshold * 144)
        return 1;
    return 0;
}
