#include "global.h"
#include "scene/collision/contact_position.h"

struct CameraPackedOffset {
    s32 x : 16;
    s32 y : 16;
    s32 z : 16;
};
void Camera_SetOffset(s32, u16 *);
static inline int scaleOffset(int n)
{
    return n >= 0 ? n >> 8 : -((-n) >> 8);
}

void Camera_BlendOffset(struct ContactPosition *target, struct ContactPosition *origin, s32 weight)
{
    struct CameraPackedOffset result;
    if (target && origin) {
        if (weight < 0)
            weight = 0;
        if (weight > 256)
            weight = 256;
        result.x = scaleOffset(target->x * weight + origin->x * (256 - weight));
        result.y = scaleOffset(target->y * weight + origin->y * (256 - weight));
        result.z = scaleOffset(target->z * weight + origin->z * (256 - weight));
        Camera_SetOffset(8, (u16 *)&result);
    }
}
