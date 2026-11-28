#include "global.h"
#include "scene/camera/camera_tracking.h"
s32 CameraFollow_ConvertDistanceScale(struct CameraTracking *, s32);
void CameraFollow_Initialize(struct CameraTracking *tracking, struct CameraPosition *first,
                             struct CameraPosition *second, u32 flags)
{
    tracking->first = first;
    tracking->second = second;
    tracking->scale = 0;
    tracking->scaleStep = 1;
    tracking->minimum = 0;
    tracking->maximum = 256;
    tracking->divisor = CameraFollow_ConvertDistanceScale(tracking, 0x1000);
    tracking->flags = flags;
    tracking->requests = 0;
    tracking->active = 0;
    tracking->blend = 0;
    tracking->followMode = 32;
}
