#include "scene/camera/camera_tracking.h"
#include "engine/word_flags.h"
int abs(int);
u16 Sqrt(u32);
s32 Div(s32, s32);
void Camera_SetPosition(struct CameraPosition *);
static inline s32 CameraTracking_Shift(s32 value, u32 bits)
{
    return value >= 0 ? value >> bits : -((-value) >> bits);
}
void CameraTracking_UpdatePosition(struct CameraTracking *tracking)
{
    struct CameraPosition *first = tracking->first;
    struct CameraPosition *second = tracking->second;
    s32 x = second->x - first->x;
    s32 z = second->z - first->z;
    s32 value = Div(Sqrt(x * x + z * z), tracking->divisor);
    s32 delta = value - tracking->scale;
    s32 factor;
    struct CameraPosition position;
    if (abs(delta) < tracking->scaleStep)
        tracking->scale = value;
    else if (delta > 0)
        tracking->scale += tracking->scaleStep;
    else if (delta < 0)
        tracking->scale -= tracking->scaleStep;
    if (tracking->scale < tracking->minimum)
        tracking->scale = tracking->minimum;
    if (tracking->scale > tracking->maximum)
        tracking->scale = tracking->maximum;
    factor = CameraTracking_Shift(tracking->scale * tracking->blend, 7);
    position.x = first->x + CameraTracking_Shift((second->x - first->x) * factor, 8);
    if (WordFlags_Test(&tracking->flags, 1))
        position.y = first->y + 150;
    else
        position.y = first->y + CameraTracking_Shift((second->y - first->y) * factor, 8);
    position.z = first->z + CameraTracking_Shift((second->z - first->z) * factor, 8);
    Camera_SetPosition(&position);
}
