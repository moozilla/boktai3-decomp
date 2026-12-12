#include "global.h"
#include "gba/syscall.h"
#include "bosses/hresvelgr/hresvelgr_travel.h"
#include "scene/motion/contact_position_motion.h"

static inline void SetSpeed(struct ContactPosition *v, s32 speed)
{
    u16 length = Sqrt(v->x * v->x + v->y * v->y + v->z * v->z);
    if (length) {
        v->x = Div(v->x * speed, length);
        v->y = Div(v->y * speed, length);
        v->z = Div(v->z * speed, length);
    }
}

static inline s32 DotXZ(const struct ContactPosition *a, const struct ContactPosition *b)
{
    return a->x * b->x + a->z * b->z;
}

static inline void SubtractPositions(struct ContactPosition *out, const struct SceneVec *target,
                                     const struct SceneVec *position)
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

    SubtractPositions(&delta, &actor->target, &actor->position);
    y = delta.y;
    if ((u32)(y + 15) <= 30) {
        y = y > 0 ? 16 : -16;
    }
    y = y >= 0 ? y >> 4 : -(-y >> 4);
    SetSpeed(&delta, 12);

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
    SetSpeed(velocity, 12);
    velocity->y = y;
    actor->velocity = *velocity;
}
