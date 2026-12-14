#include "bosses/hresvelgr/hresvelgr_motion.h"

static inline s32 DotXZ(const struct ContactPosition *a, const struct ContactPosition *b)
{
    return a->x * b->x + a->z * b->z;
}

static inline void SubtractPositions(struct ContactPosition *out,
                                     const struct ContactPosition *target,
                                     const struct ContactPosition *position)
{
    out->x = target->x - position->x;
    out->y = target->y - position->y;
    out->z = target->z - position->z;
}

void Hresvelgr_SteerTowardTarget(struct HresvelgrTravelActor *actor)
{
    struct ContactPosition delta, left, right;
    struct ContactPosition *velocity = &actor->delta;
    s32 y;

    SubtractPositions(&delta, &actor->target, &actor->base.body.position);
    y = delta.y;
    if ((u32)(y + 15) <= 30) {
        y = y > 0 ? 16 : -16;
    }
    y = y >= 0 ? y >> 4 : -(-y >> 4);
    Hresvelgr_SetSpeed(&delta, 12);

    ContactPosition_Set(
        &left,
        SceneActor_ChargeComponent(velocity->x * gSineTable[68] - velocity->z * gSineTable[4]),
        velocity->y,
        SceneActor_ChargeComponent(velocity->x * gSineTable[4] + velocity->z * gSineTable[68]));
    ContactPosition_Set(
        &right,
        SceneActor_ChargeComponent(velocity->x * gSineTable[68] + velocity->z * gSineTable[4]),
        velocity->y,
        SceneActor_ChargeComponent(-velocity->x * gSineTable[4] + velocity->z * gSineTable[68]));

    if (DotXZ(velocity, &left) <= DotXZ(velocity, &delta)) {
        velocity->x = delta.x;
        velocity->z = delta.z;
    } else if (DotXZ(&left, &delta) <= DotXZ(&right, &delta))
        *velocity = right;
    else
        *velocity = left;
    Hresvelgr_SetSpeed(velocity, 12);
    velocity->y = y;
    actor->base.body.motion = *velocity;
}
