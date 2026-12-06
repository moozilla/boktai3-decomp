#include "global.h"
#include "engine/ram.h"
#include "scene/camera/scene_camera_controller.h"
// Sets the active camera secondaryMode to 0 (follow the player look point)

void Camera_ClearSecondaryMode(void)
{
    struct SceneCameraController *camera = gActiveCamera;
    if (camera != NULL)
        camera->secondaryMode = 0;
}
