#include "scene/camera/scene_camera_controller.h"
#include "global.h"
void Camera_ClampDiagonalPosition(struct SceneCameraController *camera, struct CameraPosition *position)
{
    s32 diagonal = position->z - position->x;
    s32 adjust;
    if (diagonal < camera->minBounds[0]) {
        adjust = (camera->minBounds[0] - diagonal) >> 1;
        position->x -= adjust;
        position->z += adjust;
    } else if (diagonal > camera->maxBounds[0]) {
        adjust = (diagonal - camera->maxBounds[0]) >> 1;
        position->x += adjust;
        position->z -= adjust;
    }
    diagonal = position->z + position->x - position->y;
    if (diagonal < camera->minBounds[1]) {
        adjust = (camera->minBounds[1] - diagonal) >> 1;
        position->x += adjust;
        position->z += adjust;
    } else if (diagonal > camera->maxBounds[1]) {
        adjust = (diagonal - camera->maxBounds[1]) >> 1;
        position->x -= adjust;
        position->z -= adjust;
    }
}
