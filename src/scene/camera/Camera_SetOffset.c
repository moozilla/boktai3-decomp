#include "global.h"
#include "engine/ram.h"
#include "scene/camera/scene_camera_controller.h"

void Camera_SetOffset(s32 duration, struct CameraPosition *target)
{
    struct SceneCameraController *camera = (struct SceneCameraController *)gActiveCamera;
    if (camera) {
        camera->target.x = target->x;
        camera->target.y = target->y;
        camera->target.z = target->z;
        if (duration <= 1) {
            camera->secondaryMode = 1;
        } else {
            camera->secondaryTimer = duration;
            camera->secondaryMode = 2;
        }
    }
}
