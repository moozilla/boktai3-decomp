#include "engine/word_flags.h"
#include "scene/camera/camera_tracking.h"
s32 Camera_CalculateDistanceScale(struct CameraTracking *);
void CameraTracking_UpdatePosition(struct CameraTracking *);
void Camera_ResetOffset(s32);
void CameraTracking_Update(struct CameraTracking *tracking)
{
    if (WordFlags_Test(&tracking->requests, 1)) {
        if (!tracking->active) {
            tracking->active = 1;
            tracking->scale = Camera_CalculateDistanceScale(tracking);
            tracking->blend = 0;
        }
        CameraTracking_UpdatePosition(tracking);
        if (tracking->blend < 128)
            tracking->blend++;
    } else {
        tracking->active = 0;
        Camera_ResetOffset(tracking->followMode);
    }
    tracking->requests = 0;
}
