#include "scene/camera/camera_tracking.h"
#include "global.h"
u16 Sqrt(u32);
s32 Div(s32, s32);
s32 Camera_CalculateDistanceScale(struct CameraTracking *tracking)
{
    struct CameraPosition *first = tracking->first;
    struct CameraPosition *second = tracking->second;
    s32 x = second->x - first->x;
    s32 z = second->z - first->z;
    s32 value = Div(Sqrt(x * x + z * z), tracking->divisor);
    if (value < tracking->minimum)
        value = tracking->minimum;
    if (value > tracking->maximum)
        value = tracking->maximum;
    return value;
}
