#include "scene/camera/scene_camera_controller.h"
#include "global.h"
void Camera_ClampCenteredPosition(struct SceneCameraController *bounds, s16 *position)
{
    s32 half = position[1] >> 1;
    s32 x = position[0] - half;
    s32 z = position[2] - half;
    if (x < bounds->minBounds[0])
        x = bounds->minBounds[0];
    else if (x > bounds->maxBounds[0])
        x = bounds->maxBounds[0];
    if (z < bounds->minBounds[1])
        z = bounds->minBounds[1];
    else if (z > bounds->maxBounds[1])
        z = bounds->maxBounds[1];
    position[0] = x + half;
    position[2] = z + half;
}
