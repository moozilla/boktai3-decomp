#include "global.h"
#include "scene/camera/scene_camera_controller.h"
#include "engine/ram.h"

void Camera_ClearTargetOffset(void)
{
    struct SceneCameraController *camera = (struct SceneCameraController *)gActiveCamera;
    if (camera != NULL) {
        camera->offsetX = 0;
        camera->offsetY = 0;
        camera->offsetZ = 0;
    }
}
