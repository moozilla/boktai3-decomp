#include "global.h"
#include "ui/hud/scene_indicator.h"
#include "bosses/hresvelgr/hresvelgr_travel.h"
extern s16 gSineTable[];
s32 Math_Atan2(s32, s32);
static inline s32 Scale(s32 x)
{
    return x >= 0 ? x >> 12 : -(-x >> 12);
}
static inline void SetVelocity(struct ContactPosition *v, u32 angle, s32 speed)
{
    v->x = Scale(gSineTable[(angle + 64) & 255] * speed);
    v->y = 0;
    v->z = Scale(gSineTable[angle & 255] * speed);
}
s32 Hresvelgr_UpdateTravel(struct HresvelgrTravelActor *a)
{
    struct HresvelgrTravelActor *saved = a;
    s32 result = 0;
    struct ContactPosition *position = &a->base.body.position, *target = &a->target;
    s32 angle = Math_Atan2(target->x - position->x, target->z - position->z);
    s32 x = position->x - target->x, z = position->z - target->z;
    s32 delta;
    s32 next;
    s32 value;
    u32 mask;
    if (x * x + z * z <= a->travelSpeed * a->travelSpeed) {
        SetVelocity(&a->base.body.motion, a->base.body.direction, a->travelSpeed);
        result = 1;
    }
    delta = (angle - a->base.body.direction) & 255;
    if ((u32)(delta - 129) <= 124)
        next = a->base.body.direction - 2;
    else {
        s32 diff = delta - 3;
        next = angle;
        if ((u32)diff <= 125)
            next = a->base.body.direction + 2;
    }
    a->base.body.direction = next;
    value = (a->base.body.direction + 96) >> 6;
    mask = 3;
    mask &= value;
    a->base.animationFacing4 = mask;
    value = (a->base.body.direction + 112) >> 5;
    mask = 7;
    mask &= value;
    a->base.animationFacing8 = mask;
    SetVelocity(&a->base.body.motion, next, saved->travelSpeed);
    return result;
}
