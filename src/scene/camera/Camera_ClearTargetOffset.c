#include "global.h"
#include "scene/camera/scene_camera_controller.h"
#include "engine/ram.h"

void Camera_ClearTargetOffset(void)
{
    struct SceneCameraController *camera = gActiveCamera;
    if (camera != NULL) {
        camera->offset.x = 0;
        camera->offset.y = 0;
        camera->offset.z = 0;
    }
}
