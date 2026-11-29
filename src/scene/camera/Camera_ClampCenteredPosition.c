#include "scene/camera/scene_camera_controller.h"
#include "global.h"
void Camera_ClampCenteredPosition(struct SceneCameraController *bounds,
                                  struct CameraPosition *position)
{
    s32 half = position->y >> 1;
    s32 x = position->x - half;
    s32 z = position->z - half;
    if (x < bounds->minBounds[0])
        x = bounds->minBounds[0];
    else if (x > bounds->maxBounds[0])
        x = bounds->maxBounds[0];
    if (z < bounds->minBounds[1])
        z = bounds->minBounds[1];
    else if (z > bounds->maxBounds[1])
        z = bounds->maxBounds[1];
    position->x = x + half;
    position->z = z + half;
}
