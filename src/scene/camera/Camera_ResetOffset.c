#include "global.h"
#include "scene/camera/scene_camera_controller.h"
#include "engine/ram.h"

void Camera_ResetOffset(s32 duration)
{
    struct SceneCameraController *camera = (struct SceneCameraController *)gActiveCamera;
    if (camera != NULL) {
        if (duration <= 1) {
            camera->secondaryMode = 0;
        } else {
            camera->secondaryTimer = duration;
            camera->secondaryMode = 3;
        }
    }
}
