#include "global.h"
#include "bosses/hresvelgr/hresvelgr_travel.h"
#include "scene/motion/scene_facing.h"
u16 Sqrt(u32);
static inline void SetTravelTime(struct HresvelgrTravelActor *actor, u32 time)
{
    actor->travel = time;
    if ((u16)time <= 1)
        actor->travel = 2;
}
s32 Hresvelgr_SetTargetPosition(struct HresvelgrTravelActor *actor, struct ContactPosition *target)
{
    struct ContactPosition delta;
    struct ContactPosition *out;
    struct ContactPosition *position;
    actor->target = *target;
    actor->base.body.direction = (actor->side << 6) | 0x80u;
    actor->base.animationFacing4 = SceneFacing_FourWay(actor->base.body.direction);
    actor->base.animationFacing8 = SceneFacing_EightWay(actor->base.body.direction);
    out = &delta;
    position = &actor->base.body.position;
    delta.x = target->x - position->x;
    out->y = target->y - position->y;
    out->z = target->z - position->z;
    SetTravelTime(actor, (Sqrt(delta.x * delta.x + out->z * out->z)) * 628 / 25600);
    /* All three direct ROM callers discard the incidental return register. */
}
